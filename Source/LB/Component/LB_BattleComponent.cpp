// Fill out your copyright notice in the Description page of Project Settings.


#include "Component/LB_BattleComponent.h"
#include "Component/LB_EquipComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "MotionWarpingComponent.h"
#include "AbilitySystemInterface.h"
#include "IPropertyTable.h"
#include "GameFramework/Character.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Utility/LB_NativeGameplayTag.h"

ULB_BattleComponent::ULB_BattleComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool ULB_BattleComponent::RequestNormalAttack()
{
	return RequestAttackByTag(TAG_ATK_Normal);
}

bool ULB_BattleComponent::RequestStrongAttack()
{
	UAbilitySystemComponent* ASC = ResolveAbilitySystemComponent();
	if (!CanRequestAttack(ASC))
	{
		return false;
	}

	// 기존 StrongATK 흐름 유지: Input.RightClick 이벤트를 ASC OwnerActor(PlayerState)에 먼저 전달
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
		ASC->GetOwnerActor(),
		TAG_Input_Strong,
		FGameplayEventData()
	);

	return RequestAttackByTag(TAG_ATK_Strong);
}

bool ULB_BattleComponent::RequestAttackByTag(const FGameplayTag& AttackTag)
{
	if (!AttackTag.IsValid())
	{
		return false;
	}

	// GAS 초기화(InitAbilityActorInfo) 전이거나 Avatar가 Owner가 아니면 요청하지 않음
	UAbilitySystemComponent* ASC = ResolveAbilitySystemComponent();
	if (!CanRequestAttack(ASC))
	{
		return false;
	}

	// 클라이언트에서 호출해도 ASC가 Ability의 Net Execution Policy에 따라 서버로 전달하며, 실행 가능 여부는 서버가 확정
	return ASC->TryActivateAbilitiesByTag(FGameplayTagContainer(AttackTag));
}

UAbilitySystemComponent* ULB_BattleComponent::ResolveAbilitySystemComponent() const
{
	const IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(GetOwner());
	return ASI ? ASI->GetAbilitySystemComponent() : nullptr;
}

bool ULB_BattleComponent::CanRequestAttack(const UAbilitySystemComponent* ASC) const
{
	return ASC && ASC->GetAvatarActor() == GetOwner();
}
void ULB_BattleComponent::BindCombatStateEvents()
{
	if (bATKBound) return;

	UAbilitySystemComponent* ASC = ResolveAbilitySystemComponent();
	if (!ASC) return;

	ASC->RegisterGameplayTagEvent(TAG_State_Action_Attacking, EGameplayTagEventType::NewOrRemoved)
		.AddUObject(this, &ULB_BattleComponent::OnATKTagChanged);
	// 스킬도 평타와 같은 방식으로 무기를 손에 든다
	ASC->RegisterGameplayTagEvent(TAG_State_Action_Skill, EGameplayTagEventType::NewOrRemoved)
		.AddUObject(this, &ULB_BattleComponent::OnATKTagChanged);
	bATKBound = true;
}

void ULB_BattleComponent::OnATKTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !OwnerActor->HasAuthority()) return;

	ULB_EquipComponent* EquipComp = OwnerActor->FindComponentByClass<ULB_EquipComponent>();
	if (!EquipComp) return;

	if (NewCount > 0)
	{
		EquipComp->EnterCombat();
		return;
	}

	// 스킬이 평타를 캔슬하면 스킬 태그가 붙은 뒤에 평타 태그가 빠진다. 아직 공격 중이면 복귀를 예약하지 않는다
	const UAbilitySystemComponent* ASC = ResolveAbilitySystemComponent();
	if (ASC && (ASC->HasMatchingGameplayTag(TAG_State_Action_Attacking)
		|| ASC->HasMatchingGameplayTag(TAG_State_Action_Skill)))
		return;

	EquipComp->ReserveExitCombat();
}


bool ULB_BattleComponent::RequestComboInput(const FGameplayTag& InputTag)
{
	UAbilitySystemComponent* ASC = ResolveAbilitySystemComponent();
	if (!CanRequestAttack(ASC) || !InputTag.IsValid()) return false;

	// 콤보 진행 중: 윈도우 열려있을 때만 버퍼에 저장
	if (ASC->HasMatchingGameplayTag(TAG_State_Action_Attacking))
	{
		if (bComboWindowOpen)
		{
			BufferedInput = InputTag;
			return true;
		}
		return false;
	}

	// 콤보 시작: 버퍼에 넣고 GA 활성화 (GA가 ConsumeStartSection으로 꺼내감)
	BufferedInput = InputTag;
	return ASC->TryActivateAbilitiesByTag(FGameplayTagContainer(TAG_Ability_Combo));
}

bool ULB_BattleComponent::ConsumeStartSection(FName& OutSection)
{
	const FGameplayTag Input = BufferedInput;
	BufferedInput = FGameplayTag();
	return TryAdvance(Input, OutSection);
}

void ULB_BattleComponent::OpenComboWindow()
{
	bComboWindowOpen = true;
	BufferedInput = FGameplayTag(); // 윈도우 이전 입력은 버림
}

bool ULB_BattleComponent::CloseComboWindow(FName& OutNextSection)
{
	bComboWindowOpen = false;
	const FGameplayTag Input = BufferedInput;
	BufferedInput = FGameplayTag();
	return Input.IsValid() && TryAdvance(Input, OutNextSection);
}

void ULB_BattleComponent::ResetCombo()
{
	CurrentComboState = TAG_Combo_None;
	BufferedInput = FGameplayTag();
	bComboWindowOpen = false;
}

const FName ULB_BattleComponent::WarpTargetName(TEXT("AttackTarget"));

void ULB_BattleComponent::UpdateAttackWarpTarget()
{
	ACharacter* Owner = Cast<ACharacter>(GetOwner());
	if (!Owner) return;

	UMotionWarpingComponent* MW = Owner->FindComponentByClass<UMotionWarpingComponent>();
	if (!MW) return;

	const FVector MyLoc = Owner->GetActorLocation();
	const FVector Forward = Owner->GetActorForwardVector();

	TArray<AActor*> Overlaps;
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjTypes { UEngineTypes::ConvertToObjectType(ECC_Pawn) };
	UKismetSystemLibrary::SphereOverlapActors(this, MyLoc, WarpSearchRadius, ObjTypes,
		ACharacter::StaticClass(), { Owner }, Overlaps);

	AActor* Best = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();

	for (AActor* A : Overlaps)
	{
		// TODO: 몬스터 판정 (팀 태그/인터페이스 등), 사망 체크
		FVector ToTarget = A->GetActorLocation() - MyLoc;
		ToTarget.Z = 0.f;
		const float DistSq = ToTarget.SizeSquared();
		if (FVector::DotProduct(ToTarget.GetSafeNormal(), Forward) < WarpFacingDot) continue;
		if (DistSq < BestDistSq) { BestDistSq = DistSq; Best = A; }
	}

	if (!Best)
	{
		// 타겟 없으면 제거 → 원래 루트모션 그대로 재생
		MW->RemoveWarpTarget(WarpTargetName);
		return;
	}

	FVector Dir = Best->GetActorLocation() - MyLoc;
	Dir.Z = 0.f;
	const float Dist = Dir.Size();
	Dir = Dir.GetSafeNormal();

	// 타겟 앞 StopDistance 지점, 최대 이동거리 클램프
	const float MoveDist = FMath::Clamp(Dist - WarpStopDistance, 0.f, WarpMaxDistance);
	const FVector WarpLoc = MyLoc + Dir * MoveDist;

	MW->AddOrUpdateWarpTargetFromLocationAndRotation(WarpTargetName, WarpLoc, Dir.Rotation());
}

bool ULB_BattleComponent::TryAdvance(const FGameplayTag& InputTag, FName& OutSection)
{
	if (!InputTag.IsValid()) return false;

	const FLB_DT_ComboInfo* Row = ComboMap.Find(TPair<FGameplayTag, FGameplayTag>(CurrentComboState, InputTag));
	if (!Row) return false;

	CurrentComboState = Row->ToState;
	OutSection = Row->MontageSection;
	return true;
}

void ULB_BattleComponent::BeginPlay()
{
	Super::BeginPlay();

	CurrentComboState = TAG_Combo_None;
	if (!ComboTable) return;

	ComboTable->ForeachRow<FLB_DT_ComboInfo>(TEXT("ComboCache"),
		[this](const FName& Key, const FLB_DT_ComboInfo& Row)
		{
			const auto MapKey = TPair<FGameplayTag, FGameplayTag>(Row.FromState, Row.InputTag);
			// 중복 키 검증
			if (ComboMap.Contains(MapKey))
			{
				//UE_LOG(LogTemp, Error, TEXT("Combo 중복 행: %s"), *Key.ToString());
				return;
			}
			ComboMap.Add(MapKey, Row);
		});
}
