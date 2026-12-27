// Fill out your copyright notice in the Description page of Project Settings.


#include "Subsystem/LB_SoundSubsystem.h"

#include "Components/AudioComponent.h"
#include "Data/LB_DT_Sound.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "LB.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/SoundBase.h"
#include "Subsystem/LB_GameInstance.h"
#include "TimerManager.h"

namespace
{
	const TCHAR* MapBGMPrefix = TEXT("Sound.BGM.Map.");

	// GameUserSettings.ini 저장 위치. 키 순서 = ELB_SoundVolume
	const TCHAR* VolumeSection = TEXT("LB.Sound");
	const TCHAR* VolumeKeys[] = { TEXT("Master"), TEXT("BGM"), TEXT("SFX"), TEXT("UI") };
	static_assert(UE_ARRAY_COUNT(VolumeKeys) == static_cast<int32>(ELB_SoundVolume::MAX), "VolumeKeys와 ELB_SoundVolume 개수가 다름");
}

bool ULB_SoundSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (IsRunningDedicatedServer())
		return false;

	return Super::ShouldCreateSubsystem(Outer);
}

void ULB_SoundSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	LoadVolumes();

	WorldInitHandle = FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &ULB_SoundSubsystem::OnWorldInitializedActors);
}

void ULB_SoundSubsystem::Deinitialize()
{
	FWorldDelegates::OnWorldInitializedActors.Remove(WorldInitHandle);

	if (FadingBGMComponent)
	{
		FadingBGMComponent->Stop();
		FadingBGMComponent = nullptr;
	}
	if (BGMComponent)
	{
		BGMComponent->Stop();
		BGMComponent = nullptr;
	}
	CurrentBGMRow = NAME_None;
	LoadedSounds.Reset();
	LastPlayTimes.Reset();

	Super::Deinitialize();
}

ULB_SoundSubsystem* ULB_SoundSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	if (!GI)
		return nullptr; // 에디터 애니 프리뷰 / 데디 서버

	return GI->GetSubsystem<ULB_SoundSubsystem>();
}

#pragma region SFX

bool ULB_SoundSubsystem::PlaySFX(FGameplayTag SoundTag, FVector Location, float VolumeMultiplier)
{
	if (!CanPlay() || VolumeMultiplier <= 0.f)
		return false;

	const FLB_DT_Sound* Row = FindRow(SoundTag);
	if (!Row || !PassMinInterval(SoundTag, *Row))
		return false;

	USoundBase* Sound = PickSound(*Row, true);
	if (!Sound)
		return false;

	const float Volume = Row->VolumeMultiplier * VolumeMultiplier * GetFinalVolume(ELB_SoundVolume::SFX);
	if (Volume <= 0.f)
		return false;

	const float Pitch = FMath::FRandRange(Row->PitchMin, FMath::Max(Row->PitchMin, Row->PitchMax));

	// 엔진이 Active Sound를 관리하므로 컴포넌트 풀 없이 fire-and-forget
	UGameplayStatics::PlaySoundAtLocation(GetWorld(), Sound, Location, FRotator::ZeroRotator, Volume, Pitch, 0.f,
	                                      Row->Attenuation, Row->Concurrency);
	return true;
}

bool ULB_SoundSubsystem::PlayUISound(FGameplayTag SoundTag, float VolumeMultiplier)
{
	if (!CanPlay() || VolumeMultiplier <= 0.f)
		return false;

	const FLB_DT_Sound* Row = FindRow(SoundTag);
	if (!Row || !PassMinInterval(SoundTag, *Row))
		return false;

	USoundBase* Sound = PickSound(*Row, true);
	if (!Sound)
		return false;

	const float Volume = Row->VolumeMultiplier * VolumeMultiplier * GetFinalVolume(ELB_SoundVolume::UI);
	if (Volume <= 0.f)
		return false;

	const float Pitch = FMath::FRandRange(Row->PitchMin, FMath::Max(Row->PitchMin, Row->PitchMax));
	UGameplayStatics::PlaySound2D(GetWorld(), Sound, Volume, Pitch, 0.f, Row->Concurrency, nullptr, true);
	return true;
}

#pragma endregion

#pragma region BGM

bool ULB_SoundSubsystem::PlayBGM(FGameplayTag BGMTag, float FadeTime)
{
	if (!CanPlay() || !BGMTag.IsValid())
		return false;

	// 행 이름 그대로 비교해야 같은 BGM 재요청을 걸러낼 수 있으므로 BGM은 부모 폴백 없이 정확히 찾는다
	const FName RowName = BGMTag.GetTagName();
	const FLB_DT_Sound* Row = FindRowExact(RowName);
	if (!Row)
	{
		UE_LOG(LogLB, Warning, TEXT("SoundData에 BGM 행 없음: %s"), *RowName.ToString());
		return false;
	}

	return PlayBGMRow(RowName, *Row, FadeTime);
}

bool ULB_SoundSubsystem::PlayBGMRow(FName RowName, const FLB_DT_Sound& Row, float FadeTime)
{
	if (CurrentBGMRow == RowName && BGMComponent && BGMComponent->IsPlaying())
		return true;

	USoundBase* Sound = PickSound(Row, false);
	if (!Sound)
		return false;

	const float Fade = FadeTime >= 0.f ? FadeTime : Row.FadeTime;

	// 이전에 꺼지던 BGM은 바로 정리하고, 지금 BGM은 페이드아웃
	if (FadingBGMComponent)
	{
		FadingBGMComponent->Stop();
		FadingBGMComponent = nullptr;
	}
	if (BGMComponent)
	{
		if (Fade > 0.f)
		{
			BGMComponent->FadeOut(Fade, 0.f);
			FadingBGMComponent = BGMComponent;
		}
		else
		{
			BGMComponent->Stop();
		}
		BGMComponent = nullptr;
	}

	CurrentBGMRow = RowName;
	CurrentBGMRowVolume = Row.VolumeMultiplier;

	// 맵 이동에도 이어지도록 bPersistAcrossLevelTransition = true, 직접 관리하므로 bAutoDestroy = false
	BGMComponent = UGameplayStatics::CreateSound2D(GetWorld(), Sound, 1.f, 1.f, 0.f, Row.Concurrency, true, false);
	if (!BGMComponent)
		return false;

	BGMComponent->bIsUISound = true; // 일시정지 중에도 재생
	ApplyBGMVolume();

	if (Fade > 0.f)
	{
		BGMComponent->FadeIn(Fade, 1.f);
	}
	else
	{
		BGMComponent->Play();
	}
	return true;
}

void ULB_SoundSubsystem::StopBGM(float FadeTime)
{
	if (BGMComponent)
	{
		if (FadeTime > 0.f)
		{
			BGMComponent->FadeOut(FadeTime, 0.f);
		}
		else
		{
			BGMComponent->Stop();
		}
	}
	CurrentBGMRow = NAME_None;
}

void ULB_SoundSubsystem::ApplyBGMVolume()
{
	if (BGMComponent)
	{
		BGMComponent->SetVolumeMultiplier(CurrentBGMRowVolume * GetFinalVolume(ELB_SoundVolume::BGM));
	}
}

void ULB_SoundSubsystem::OnWorldInitializedActors(const UWorld::FActorsInitializedParams& Params)
{
	UWorld* World = Params.World;
	if (!World || !World->IsGameWorld())
		return;

	// PIE 멀티 클라는 GameInstance가 여러 개라 델리게이트가 모두에게 불린다 → 내 월드만 처리
	if (World->GetGameInstance() != GetGameInstance())
		return;

	// 레벨 로드 직후라 한 틱 뒤에 재생
	TWeakObjectPtr<ULB_SoundSubsystem> WeakThis(this);
	TWeakObjectPtr<UWorld> WeakWorld(World);
	World->GetTimerManager().SetTimerForNextTick([WeakThis, WeakWorld]()
	{
		if (WeakThis.IsValid() && WeakWorld.IsValid())
		{
			WeakThis->PlayMapBGM(WeakWorld.Get());
		}
	});
}

void ULB_SoundSubsystem::PlayMapBGM(UWorld* World)
{
	if (!CanPlay())
		return;

	const FString MapName = UGameplayStatics::GetCurrentLevelName(World, true); // PIE 접두어 제거
	const FName RowName(*FString::Printf(TEXT("%s%s"), MapBGMPrefix, *MapName));

	// 행이 없으면 지금 BGM 유지 (같은 BGM을 쓰는 맵끼리 이동할 때 끊기지 않게)
	if (const FLB_DT_Sound* Row = FindRowExact(RowName))
	{
		PlayBGMRow(RowName, *Row, -1.f);
	}
}

#pragma endregion

#pragma region Volume

void ULB_SoundSubsystem::SetVolume(ELB_SoundVolume Category, float NewVolume)
{
	if (Category >= ELB_SoundVolume::MAX)
		return;

	Volumes[static_cast<uint8>(Category)] = FMath::Clamp(NewVolume, 0.f, 1.f);

	if (Category == ELB_SoundVolume::Master || Category == ELB_SoundVolume::BGM)
	{
		ApplyBGMVolume();
	}
}

float ULB_SoundSubsystem::GetVolume(ELB_SoundVolume Category) const
{
	if (Category >= ELB_SoundVolume::MAX)
		return 0.f;

	return Volumes[static_cast<uint8>(Category)];
}

void ULB_SoundSubsystem::LoadVolumes()
{
	if (!GConfig)
		return;

	for (int32 i = 0; i < UE_ARRAY_COUNT(VolumeKeys); ++i)
	{
		float Saved = 1.f;
		if (GConfig->GetFloat(VolumeSection, VolumeKeys[i], Saved, GGameUserSettingsIni))
			Volumes[i] = FMath::Clamp(Saved, 0.f, 1.f);
	}
}

void ULB_SoundSubsystem::SaveVolumes() const
{
	if (!GConfig)
		return;

	for (int32 i = 0; i < UE_ARRAY_COUNT(VolumeKeys); ++i)
		GConfig->SetFloat(VolumeSection, VolumeKeys[i], Volumes[i], GGameUserSettingsIni);

	GConfig->Flush(false, GGameUserSettingsIni);
}

float ULB_SoundSubsystem::GetFinalVolume(ELB_SoundVolume Category) const
{
	return GetVolume(ELB_SoundVolume::Master) * GetVolume(Category);
}

#pragma endregion

const FLB_DT_Sound* ULB_SoundSubsystem::FindRowExact(FName RowName)
{
	if (!SoundTable && !bTriedLoadTable)
	{
		bTriedLoadTable = true;

		if (const ULB_GameInstance* GI = Cast<ULB_GameInstance>(GetGameInstance()))
		{
			SoundTable = GI->SoundData.LoadSynchronous();
		}
		ensureMsgf(SoundTable, TEXT("BP_GameInstance에 SoundData 지정 필요"));
	}

	if (!SoundTable || RowName.IsNone())
		return nullptr;

	return SoundTable->FindRow<FLB_DT_Sound>(RowName, TEXT("LB_SoundSubsystem"), false);
}

const FLB_DT_Sound* ULB_SoundSubsystem::FindRow(const FGameplayTag& SoundTag)
{
	// Sound.Hit.Slash -> Sound.Hit -> Sound 순서로 탐색
	for (FGameplayTag Current = SoundTag; Current.IsValid(); Current = Current.RequestDirectParent())
	{
		if (const FLB_DT_Sound* Row = FindRowExact(Current.GetTagName()))
			return Row;
	}
	return nullptr;
}

USoundBase* ULB_SoundSubsystem::PickSound(const FLB_DT_Sound& Row, bool bCache)
{
	if (Row.Sounds.IsEmpty())
		return nullptr;

	const int32 Index = Row.Sounds.Num() == 1 ? 0 : FMath::RandRange(0, Row.Sounds.Num() - 1);
	USoundBase* Sound = Row.Sounds[Index].LoadSynchronous();
	if (Sound && bCache)
	{
		LoadedSounds.Add(Sound);
	}
	return Sound;
}

bool ULB_SoundSubsystem::CanPlay() const
{
	const UWorld* World = GetWorld();
	return World && World->GetNetMode() != NM_DedicatedServer && FApp::CanEverRenderAudio();
}

bool ULB_SoundSubsystem::PassMinInterval(const FGameplayTag& SoundTag, const FLB_DT_Sound& Row)
{
	if (Row.MinInterval <= 0.f)
		return true;

	const double Now = FPlatformTime::Seconds();
	if (const double* LastTime = LastPlayTimes.Find(SoundTag))
	{
		if (Now - *LastTime < Row.MinInterval)
			return false;
	}
	LastPlayTimes.Add(SoundTag, Now);
	return true;
}
