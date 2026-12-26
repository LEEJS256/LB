// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/Monster/LB_MonsterBase.h"

#include "LB.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "GameplayEffectTypes.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Controller/LB_PlayerController.h"
#include "Data/LB_MonsterDataAsset.h"
#include "Data/Loot/LB_LootTableDataAsset.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "GAS/Attribute/LB_AttributeSet.h"
#include "Kismet/GameplayStatics.h"
#include "Object/Item/LB_DropItem.h"
#include "Subsystem/LB_DMGFontManager.h"
#include "Subsystem/LB_GISubsystem_Data.h"
#include "UI/LB_MonsterHPBar.h"
#include "Utility/LB_NativeGameplayTag.h"

// Sets default values
ALB_MonsterBase::ALB_MonsterBase()
{
	Set_HPComp();

	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("ASC"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);

	// 같은 액터의 서브오브젝트라 ASC에 자동 등록됨
	AttributeSet = CreateDefaultSubobject<ULB_AttributeSet>(TEXT("AttributeSet"));
}

UAbilitySystemComponent* ALB_MonsterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

bool ALB_MonsterBase::IsDead() const
{
	return AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(TAG_State_Death);
}

namespace LBMonsterAwareness
{
	// 비유한 값은 기본값, 음수는 0
	static float SanitizeNonNegative(float Value, float DefaultValue)
	{
		if (!FMath::IsFinite(Value))
		{
			return DefaultValue;
		}
		return FMath::Max(0.f, Value);
	}

	// 각 성분을 보정한 뒤 X(Min) <= Y(Max)가 되도록 정렬
	static FVector2D SanitizeRange(const FVector2D& Value, const FVector2D& DefaultValue)
	{
		const float A = SanitizeNonNegative(Value.X, DefaultValue.X);
		const float B = SanitizeNonNegative(Value.Y, DefaultValue.Y);
		return FVector2D(FMath::Min(A, B), FMath::Max(A, B));
	}
}

FLB_MonsterAwarenessSettings ALB_MonsterBase::GetAwarenessSettings() const
{
	const FLB_MonsterAwarenessSettings Defaults;
	if (!MonsterData)
	{
		return Defaults;
	}

	// 원본 DA는 변경하지 않고 사본만 정규화
	const FLB_MonsterAwarenessSettings& Source = MonsterData->Awareness;
	FLB_MonsterAwarenessSettings Result;
	Result.SightRadius = LBMonsterAwareness::SanitizeNonNegative(Source.SightRadius, Defaults.SightRadius);
	Result.AllyRadius = LBMonsterAwareness::SanitizeNonNegative(Source.AllyRadius, Defaults.AllyRadius);
	Result.WanderRadius = LBMonsterAwareness::SanitizeNonNegative(Source.WanderRadius, Defaults.WanderRadius);
	Result.DirectDelay = LBMonsterAwareness::SanitizeRange(Source.DirectDelay, Defaults.DirectDelay);
	Result.RelayDelay = LBMonsterAwareness::SanitizeRange(Source.RelayDelay, Defaults.RelayDelay);
	Result.IdleDuration = LBMonsterAwareness::SanitizeRange(Source.IdleDuration, Defaults.IdleDuration);
	return Result;
}

// Called when the game starts or when spawned
void ALB_MonsterBase::BeginPlay()
{
	Super::BeginPlay();

	BindHealthChanged();
	Begin_HPComp();

	// 서버/클라이언트 모두 Owner와 Avatar를 몬스터 자신으로 초기화
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
	}

	InitializeMonsterData();

	// 서버는 초기 GE까지 적용한 값, 클라이언트는 현재 값과 이후 Speed 복제 알림을 사용한다.
	if (AbilitySystemComponent && AttributeSet)
	{
		SpeedChangedHandle = AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(ULB_AttributeSet::GetSpeedAttribute())
			.AddUObject(this, &ThisClass::OnSpeedChanged);
		ApplyMovementSpeed(AttributeSet->GetSpeed());
	}

	// 표시 측 시체 충돌 해제: 구독 후 이미 복제된 사망 상태도 확인
	BindDeathTagEvent();
	if (IsDead())
	{
		ApplyDeathCollisionLocal();
		StartDeathDissolveLocal();
	}
}

void ALB_MonsterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AbilitySystemComponent && SpeedChangedHandle.IsValid())
	{
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(ULB_AttributeSet::GetSpeedAttribute()).Remove(SpeedChangedHandle);
		SpeedChangedHandle.Reset();
	}
	UnbindDeathTagEvent();
	ClearDeathDissolveTimers();
	Super::EndPlay(EndPlayReason);
}

void ALB_MonsterBase::ApplyMovementSpeed(float Speed)
{
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = FMath::IsFinite(Speed) ? FMath::Max(0.f, Speed) : 0.f;
	}
}

void ALB_MonsterBase::OnSpeedChanged(const FOnAttributeChangeData& Data)
{
	ApplyMovementSpeed(Data.NewValue);
}

void ALB_MonsterBase::BindDeathTagEvent()
{
	if (!AbilitySystemComponent || DeathTagHandle.IsValid())
	{
		return;
	}

	DeathTagHandle = AbilitySystemComponent->RegisterGameplayTagEvent(TAG_State_Death, EGameplayTagEventType::NewOrRemoved)
		.AddUObject(this, &ThisClass::OnDeathTagChanged);
}

void ALB_MonsterBase::UnbindDeathTagEvent()
{
	if (AbilitySystemComponent && DeathTagHandle.IsValid())
	{
		AbilitySystemComponent->RegisterGameplayTagEvent(TAG_State_Death, EGameplayTagEventType::NewOrRemoved)
			.Remove(DeathTagHandle);
	}
	DeathTagHandle.Reset();
}

void ALB_MonsterBase::OnDeathTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	if (NewCount > 0)
	{
		ApplyDeathCollisionLocal();
		StartDeathDissolveLocal();
	}
}

float ALB_MonsterBase::GetResolvedDeathLifetime() const
{
	constexpr float DefaultDeathLifetimeSeconds = 3.f;
	const float BaseLifetime = (FMath::IsFinite(DeathLifetimeSeconds) && DeathLifetimeSeconds > 0.f)
		                           ? DeathLifetimeSeconds
		                           : DefaultDeathLifetimeSeconds;

	// 디졸브가 끝나기 전에 서버가 Actor를 지우지 않도록 디졸브 시간 + 복제 여유만큼 보장
	constexpr float DissolveReplicationMargin = 0.3f;
	const float DissolveTotal = FMath::Max(DissolveStartDelay, 0.f) + FMath::Max(DissolveDuration, 0.01f) + DissolveReplicationMargin;
	return FMath::Max(BaseLifetime, DissolveTotal);
}

void ALB_MonsterBase::StartDeathDissolveLocal()
{
	// 표시 전용. 서버 전용 World에서는 메시를 그리지 않으므로 생략
	if (bDissolveScheduled || IsNetMode(NM_DedicatedServer))
	{
		return;
	}
	bDissolveScheduled = true;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (DissolveStartDelay > 0.f)
	{
		World->GetTimerManager().SetTimer(DissolveDelayTimer, this, &ThisClass::BeginDeathDissolve, DissolveStartDelay, false);
	}
	else
	{
		BeginDeathDissolve();
	}
}

void ALB_MonsterBase::BeginDeathDissolve()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	UWorld* World = GetWorld();
	if (!MeshComp || !World)
	{
		return;
	}

	// ZS ApplyDissolveMI와 동일: 모든 슬롯을 DissolveMaterial MID로 교체
	DissolveMIDs.Reset();
	if (!DissolveMaterial)
	{
		UE_LOG(LogLB, Error, TEXT("[%s] DissolveMaterial NULL"), *GetName());
		return;
	}

	for (int32 Index = 0; Index < MeshComp->GetNumMaterials(); Index++)
	{
		if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(DissolveMaterial, this))
		{
			MeshComp->SetMaterial(Index, MID);
			DissolveMIDs.Add(MID);
		}
	}

	if (DissolveMIDs.Num() == 0)
	{
		UE_LOG(LogLB, Warning, TEXT("[%s] 디졸브 대상 슬롯 없음"), *GetName());
		return;
	}

	for (UMaterialInstanceDynamic* MID : DissolveMIDs)
	{
		MID->SetScalarParameterValue(DissolveParamName, 0.f);
	}

	DissolveStartTime = World->GetTimeSeconds();
	World->GetTimerManager().SetTimer(DissolveUpdateTimer, this, &ThisClass::UpdateDeathDissolve, 1.f / 60.f, true);
}

void ALB_MonsterBase::UpdateDeathDissolve()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float Duration = FMath::Max(DissolveDuration, 0.01f);
	const float Alpha = FMath::Clamp((World->GetTimeSeconds() - DissolveStartTime) / Duration, 0.f, 1.f);

	for (UMaterialInstanceDynamic* MID : DissolveMIDs)
	{
		if (MID)
		{
			MID->SetScalarParameterValue(DissolveParamName, Alpha);
		}
	}

	if (Alpha >= 1.f)
	{
		World->GetTimerManager().ClearTimer(DissolveUpdateTimer);
		// 다 녹으면 메시(부착된 무기 포함) 숨김. Actor 제거는 서버 SetLifeSpan이 처리
		if (USkeletalMeshComponent* MeshComp = GetMesh())
		{
			MeshComp->SetVisibility(false, true);
		}
	}
}

void ALB_MonsterBase::ClearDeathDissolveTimers()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DissolveDelayTimer);
		World->GetTimerManager().ClearTimer(DissolveUpdateTimer);
	}
}

void ALB_MonsterBase::ApplyDeathCollisionLocal()
{
	if (bDeathCollisionApplied)
	{
		return;
	}
	bDeathCollisionApplied = true;

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		MoveComp->DisableMovement();
	}

	// 캡슐·메시의 게임플레이 충돌 해제. 메시는 사망 표현을 위해 보이는 상태로 유지
	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void ALB_MonsterBase::BeginDeathLifecycle()
{
	if (!HasAuthority() || bDeathLifecycleStarted)
	{
		return;
	}
	bDeathLifecycleStarted = true;

	ApplyDeathCollisionLocal();
	SetLifeSpan(GetResolvedDeathLifetime());
}

void ALB_MonsterBase::Set_HPComp()
{
	HPBarComp = CreateDefaultSubobject<UWidgetComponent>(TEXT("HPBarComp"));
	HPBarComp->SetupAttachment(GetRootComponent());
	HPBarComp->SetWidgetSpace(EWidgetSpace::Screen); // 횡스크롤이라 항상 정면으로
	HPBarComp->SetDrawSize(FVector2D(120.f, 14.f));
	HPBarComp->SetRelativeLocation(FVector(0.f, 0.f, 110.f)); // 캡슐 높이에 맞게 조절
	HPBarComp->SetPivot(FVector2D(0.5f, 1.f));
	HPBarComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HPBarComp->SetVisibility(false); // 피격 전엔 숨김
}

void ALB_MonsterBase::Begin_HPComp()
{
	if (IsNetMode(NM_DedicatedServer))
	{
		return;
	} // 서버는 UI 필요 없음

	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (!ASC) { return; }

	// Health 변경 구독은 BindHealthChanged에서 모든 World에 한 번만 연결한다
	// 초기값 세팅
	if (ULB_MonsterHPBar* Bar = Cast<ULB_MonsterHPBar>(HPBarComp->GetUserWidgetObject()))
	{
		Bar->SetHealth(ASC->GetNumericAttribute(ULB_AttributeSet::GetHealthAttribute()),
		               ASC->GetNumericAttribute(ULB_AttributeSet::GetMaxHealthAttribute()));
	}
}

void ALB_MonsterBase::BindHealthChanged()
{
	if (bHealthChangeBound || !AbilitySystemComponent)
	{
		return;
	}

	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(ULB_AttributeSet::GetHealthAttribute())
	   .AddUObject(this, &ALB_MonsterBase::OnHealthChanged);
	bHealthChangeBound = true;
}

void ALB_MonsterBase::TryNotifyDefeated(const FOnAttributeChangeData& Data)
{
	// 서버만, 초기화 중이 아닐 때, 살아있던 상태에서 0 이하로 처음 떨어진 순간만
	if (!HasAuthority() || bDefeatNotified || bApplyingDefaultAttributes)
	{
		return;
	}
	if (!(Data.OldValue > 0.f && Data.NewValue <= 0.f))
	{
		return;
	}

	// 재진입·중복 피해에 대비해 가드를 먼저 확정한 뒤 발행
	bDefeatNotified = true;
	// State.Death 부여 순서와 무관하게 서버 수명은 최초 Health 전이에서 시작
	BeginDeathLifecycle();
	// 드롭은 사망 신호보다 먼저 한 번만 시도. 실패해도 사망/Exit 처리는 계속 진행
	SpawnDeathLoot();
	OnMonsterDefeated.Broadcast(this);
}

void ALB_MonsterBase::SpawnDeathLoot()
{
	if (!HasAuthority() || !bDefeatNotified || bDeathLootProcessed)
	{
		return;
	}
	// 재진입·재호출·실패 시에도 재추첨하지 않도록 먼저 가드
	bDeathLootProcessed = true;

	// 드롭 설정은 선택 사항: 미설정이면 조용히 생략
	if (!MonsterData || !MonsterData->LootTable || !MonsterData->DropItemClass)
	{
		return;
	}

	ULB_GISubsystem_Data* DataSubsystem = ULB_GISubsystem_Data::Get_Subsystem_Data(this);
	if (!DataSubsystem)
	{
		UE_LOG(LogLB, Warning, TEXT("[%s] Data Subsystem 없음. 처치 드롭 생략."), *GetName());
		return;
	}

	if (!bLootRandomInitialized)
	{
		bLootRandomInitialized = true;
		LootRandom.GenerateNewSeed();
	}

	TArray<FLB_LootResult> Results;
	if (!MonsterData->LootTable->RollLoot(LootRandom, Results) || Results.Num() == 0)
	{
		return;
	}

	const TSubclassOf<ALB_DropItem> DropClass = MonsterData->DropItemClass;
	const float Spacing = FMath::Max(DeathDropSpacing, 0.f);
	const float CenterIndex = (Results.Num() - 1) * 0.5f;
	FVector SpreadAxis = DeathDropSpreadAxis.GetSafeNormal();
	if (SpreadAxis.IsNearlyZero())
	{
		SpreadAxis = FVector(0.f, 1.f, 0.f);
	}

	FVector BaseLocation = GetActorLocation();
	if (const UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		BaseLocation.Z -= Capsule->GetScaledCapsuleHalfHeight();
	}
	BaseLocation += DeathDropOffset;

	for (int32 Index = 0; Index < Results.Num(); ++Index)
	{
		if (!IsValid(this) || IsActorBeingDestroyed())
		{
			return;
		}

		UWorld* World = GetWorld();
		if (!IsValid(World))
		{
			return;
		}

		const FLB_LootResult& Result = Results[Index];
		if (Result.ItemCode.IsNone() || Result.Count <= 0 || !DataSubsystem->GetItemInfo(Result.ItemCode))
		{
			UE_LOG(LogLB, Warning, TEXT("[%s] 무효 Loot 결과 건너뜀 (ItemCode=%s, Count=%d)"),
				*GetName(), *Result.ItemCode.ToString(), Result.Count);
			continue;
		}

		ULevel* MonsterLevel = GetLevel();
		if (!IsValid(MonsterLevel))
		{
			UE_LOG(LogLB, Warning, TEXT("[%s] 몬스터 Level 없음. 처치 드롭 중단."), *GetName());
			return;
		}

		const FVector SpawnLocation = BaseLocation + SpreadAxis * ((Index - CenterIndex) * Spacing);
		const FTransform SpawnTransform(FRotator::ZeroRotator, SpawnLocation);

		// 몬스터가 속한 Streaming ULevel에 생성해 방 Level 해제 시 함께 제거되게 한다
		FActorSpawnParameters SpawnParams;
		SpawnParams.OverrideLevel = MonsterLevel;
		SpawnParams.bDeferConstruction = true;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		ALB_DropItem* Drop = World->SpawnActor<ALB_DropItem>(DropClass, SpawnTransform, SpawnParams);
		if (!IsValid(Drop))
		{
			UE_LOG(LogLB, Warning, TEXT("[%s] 처치 DropItem 생성 실패 (ItemCode=%s)"),
				*GetName(), *Result.ItemCode.ToString());
			continue;
		}

		Drop->InitDrop(Result.ItemCode, Result.Count);
		Drop->FinishSpawning(SpawnTransform);
	}
}

void ALB_MonsterBase::OnHealthChanged(const FOnAttributeChangeData& Data)
{
	TryNotifyDefeated(Data);

	if (IsNetMode(NM_DedicatedServer))
	{
		return;
	} // UI·데미지 폰트는 비Dedicated 경로만

	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	const float Max = ASC->GetNumericAttribute(ULB_AttributeSet::GetMaxHealthAttribute());

	if (ULB_MonsterHPBar* Bar = Cast<ULB_MonsterHPBar>(HPBarComp->GetUserWidgetObject()))
	{
		Bar->SetHealth(Data.NewValue, Max);
	}

#pragma region DMGFONT
	const float Delta = Data.OldValue - Data.NewValue;
	if (Delta > 0.f) // 깎인 경우만 (회복/초기 복제값은 무시)
	{
		if (ALB_PlayerController* LB_PC = Cast<ALB_PlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
		{
			if (auto* Mgr = LB_PC->FindComponentByClass<ULB_DMGFontManager>())
			{
				Mgr->Spawn(GetActorLocation() + FVector(0.f, 0.f, 100.f), Delta);
			}
		}
	}
#pragma endregion

	if (Data.NewValue <= 0.f)
	{
		HPBarComp->SetVisibility(false);
		return;
	}

	// 평소 피격 시에는 체력바를 켜두고 유지 (타이머로 자동 숨김 안 함)
	HPBarComp->SetVisibility(true);
}


void ALB_MonsterBase::HideHPBar()
{
	HPBarComp->SetVisibility(false);
}

void ALB_MonsterBase::ApplyDefaultAttributes(const ULB_MonsterDataAsset* Data)
{
	if (!Data || !AttributeSet)
		return;


	AttributeSet->SetMaxHealth(Data->MaxHealth);


	AttributeSet->SetHealth(Data->Health);


	AttributeSet->SetAttack(Data->Attack);
	AttributeSet->SetArmor(Data->Armor);

	AttributeSet->SetSpeed(Data->Speed);


	AttributeSet->Set_PlayerName(Data->Monster_Name);
}

void ALB_MonsterBase::InitializeMonsterData()
{
	if (!HasAuthority() || bStartupApplied || !AbilitySystemComponent)
		return;

	if (!MonsterData)
	{
		UE_LOG(LogLB, Warning, TEXT("%s: MonsterData가 설정되지 않아 초기 GAS 데이터를 적용하지 않습니다."), *GetName());
		return;
	}

	{
		// 초기 Attribute 적용으로 인한 Health 변화는 사망 완료로 취급하지 않음
		TGuardValue<bool> ApplyingGuard(bApplyingDefaultAttributes, true);
		ApplyDefaultAttributes(MonsterData);
	}

	bStartupApplied = true;

	for (const TSubclassOf<UGameplayAbility>& AbilityClass : MonsterData->StartupGA)
	{
		if (AbilityClass)
		{
			AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(AbilityClass, 1, INDEX_NONE, this));
		}
	}

	FGameplayEffectContextHandle Ctx = AbilitySystemComponent->MakeEffectContext();
	Ctx.AddSourceObject(this);
	for (const TSubclassOf<UGameplayEffect>& GEClass : MonsterData->StartupGE)
	{
		if (GEClass)
		{
			AbilitySystemComponent->ApplyGameplayEffectToSelf(GEClass->GetDefaultObject<UGameplayEffect>(), 1.f, Ctx);
		}
	}
}
