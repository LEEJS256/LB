// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/World.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LB_SoundSubsystem.generated.h"

class UAudioComponent;
class UDataTable;
class USoundBase;
struct FLB_DT_Sound;

/** 볼륨 옵션 카테고리 */
UENUM(BlueprintType)
enum class ELB_SoundVolume : uint8
{
	Master,
	BGM,
	SFX,
	UI,
	MAX UMETA(Hidden)
};

/**
 * 사운드 매니저. 맵을 이동해도 BGM이 끊기지 않도록 GameInstanceSubsystem.
 * - 데이터: 태그 → BP_GameInstance의 SoundData(DT, FLB_DT_Sound). 카메라 쉐이크와 같은 방식 (행 이름 = 태그, 부모 태그 폴백)
 * - 3D 효과음(PlaySFX): 휘두르기(ULB_AN_PlaySound), 타격(ULB_GCN_HitSound) 등. 각 클라에서 로컬로 재생, 복제/RPC 없음
 * - 2D 효과음(PlayUISound): UI 클릭 등
 * - BGM(PlayBGM): 하나만 유지, 바뀔 때 크로스페이드. 맵 로드 시 Sound.BGM.Map.<맵 이름> 행이 있으면 자동 재생
 * 데디 서버에서는 만들지 않고, PIE 데디 서버 월드에서는 재생하지 않는다.
 */
UCLASS()
class LB_API ULB_SoundSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static ULB_SoundSubsystem* Get(const UObject* WorldContextObject);

#pragma region SFX
	// 월드 위치에서 3D 효과음 재생
	UFUNCTION(BlueprintCallable, Category = "LB|Sound")
	bool PlaySFX(FGameplayTag SoundTag, FVector Location, float VolumeMultiplier = 1.f);

	// 2D 효과음 (UI). 일시정지 중에도 재생
	UFUNCTION(BlueprintCallable, Category = "LB|Sound")
	bool PlayUISound(FGameplayTag SoundTag, float VolumeMultiplier = 1.f);
#pragma endregion

#pragma region BGM
	// 같은 BGM이 재생 중이면 무시. FadeTime < 0이면 DT 행의 FadeTime 사용
	UFUNCTION(BlueprintCallable, Category = "LB|Sound")
	bool PlayBGM(FGameplayTag BGMTag, float FadeTime = -1.f);

	UFUNCTION(BlueprintCallable, Category = "LB|Sound")
	void StopBGM(float FadeTime = 1.f);
#pragma endregion

#pragma region Volume
	// 0 ~ 1. BGM은 바로 반영, 효과음은 다음 재생부터 반영. 파일로 남기려면 SaveVolumes
	UFUNCTION(BlueprintCallable, Category = "LB|Sound")
	void SetVolume(ELB_SoundVolume Category, float NewVolume);

	UFUNCTION(BlueprintPure, Category = "LB|Sound")
	float GetVolume(ELB_SoundVolume Category) const;

	// 지금 볼륨을 이 PC의 GameUserSettings.ini에 저장. 다음 실행 때 Initialize에서 읽는다
	UFUNCTION(BlueprintCallable, Category = "LB|Sound")
	void SaveVolumes() const;
#pragma endregion

private:
	const FLB_DT_Sound* FindRow(const FGameplayTag& SoundTag);
	const FLB_DT_Sound* FindRowExact(FName RowName);
	USoundBase* PickSound(const FLB_DT_Sound& Row, bool bCache);
	bool CanPlay() const;
	bool PassMinInterval(const FGameplayTag& SoundTag, const FLB_DT_Sound& Row);
	float GetFinalVolume(ELB_SoundVolume Category) const;

	bool PlayBGMRow(FName RowName, const FLB_DT_Sound& Row, float FadeTime);
	void ApplyBGMVolume();
	void LoadVolumes();

	// 맵 로드 (PIE 포함) → Sound.BGM.Map.<맵 이름> 행이 있으면 재생
	void OnWorldInitializedActors(const UWorld::FActorsInitializedParams& Params);
	void PlayMapBGM(UWorld* World);

	UPROPERTY()
	TObjectPtr<UDataTable> SoundTable;
	bool bTriedLoadTable = false;

	// 한 번 로드한 효과음은 GC되지 않게 잡아둠 (BGM은 컴포넌트가 잡고 있으므로 넣지 않음)
	UPROPERTY()
	TSet<TObjectPtr<USoundBase>> LoadedSounds;

	UPROPERTY()
	TObjectPtr<UAudioComponent> BGMComponent;

	// 크로스페이드로 꺼지는 중인 이전 BGM
	UPROPERTY()
	TObjectPtr<UAudioComponent> FadingBGMComponent;

	FName CurrentBGMRow;
	float CurrentBGMRowVolume = 1.f;

	float Volumes[static_cast<uint8>(ELB_SoundVolume::MAX)] = { 1.f, 1.f, 1.f, 1.f };
	TMap<FGameplayTag, double> LastPlayTimes;
	FDelegateHandle WorldInitHandle;
};
