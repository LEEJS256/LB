// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/GA/LB_GA_Dodge.h"
#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "Abilities/Tasks/AbilityTask_WaitInputPress.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionMoveToForce.h"
#include "Animation/AnimMontage.h"
#include "Character/LB_PlayerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/Attribute/LB_AttributeSet.h"
#include "Utility/LB_NativeGameplayTag.h"

ULB_GA_Dodge::ULB_GA_Dodge()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

void ULB_GA_Dodge::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                   const FGameplayAbilityActivationInfo ActivationInfo,
                                   const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	ACharacter* Character = Cast<ACharacter>(ActorInfo->AvatarActor.Get());
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (!Character || !ASC || !DodgeMontage)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// 1. 어트리뷰트 읽기 (활성화 시점에 캐싱, 구르기 전환 때도 같은 값 사용)
	CachedDashDistance = FallbackDashDistance;
	CachedDashDuration = FallbackDashDuration;

	bool bFound = false;
	const float DistValue = ASC->GetGameplayAttributeValue(ULB_AttributeSet::GetDashDistanceAttribute(), bFound);
	if (bFound && DistValue > 0.f)
	{
		CachedDashDistance = DistValue;
	}

	bFound = false;
	const float DurValue = ASC->GetGameplayAttributeValue(ULB_AttributeSet::GetDashDurationAttribute(), bFound);
	if (bFound && DurValue > KINDA_SMALL_NUMBER)
	{
		CachedDashDuration = DurValue;
	}

	// 2. 1타는 항상 스텝 (기본 뒷스텝, 앞 입력일 때만 앞스텝)
	const bool bBackward = !IsHoldingForward(Character);
	CurrentDodgeType = bBackward ? ELB_DodgeType::StepBackward : ELB_DodgeType::StepForward;

	const FLB_DodgeMotion& Motion = GetMotion(CurrentDodgeType);
	const int32 SectionIndex = DodgeMontage->GetSectionIndex(Motion.Section);
	if (SectionIndex == INDEX_NONE)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	K2_AddGameplayCue(TAG_GameplayCue_Dash, FGameplayEffectContextHandle(), true);

	// 3. 몽타주 (섹션 길이를 이동 시간에 맞춤)
	const float PlayRate = DodgeMontage->GetSectionLength(SectionIndex) / GetMotionDuration(Motion);
	UAbilityTask_PlayMontageAndWait* MontageTask =
		UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
			this, NAME_None, DodgeMontage, PlayRate, Motion.Section);
	if (!MontageTask)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	MontageTask->OnCompleted.AddDynamic(this, &ThisClass::OnMontageFinished);
	MontageTask->OnBlendOut.AddDynamic(this, &ThisClass::OnMontageFinished);
	MontageTask->OnInterrupted.AddDynamic(this, &ThisClass::OnMontageFinished);
	MontageTask->OnCancelled.AddDynamic(this, &ThisClass::OnMontageFinished);
	MontageTask->ReadyForActivation();

	// 4. 이동
	StartMove(Character, Motion, bBackward);

	// 5. 스텝 중 재입력 대기 → 구르기 섹션으로 전환
	UAbilityTask_WaitInputPress* InputTask = UAbilityTask_WaitInputPress::WaitInputPress(this, false);
	InputTask->OnPress.AddDynamic(this, &ThisClass::OnDodgeInputPressed);
	InputTask->ReadyForActivation();

	// 6. 노티파이 이벤트 대기
	UAbilityTask_WaitGameplayEvent* WaitTask =
		UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, EndEventTag);
	WaitTask->EventReceived.AddDynamic(this, &ThisClass::OnEndEvent);
	WaitTask->ReadyForActivation();
}

void ULB_GA_Dodge::OnDodgeInputPressed(float TimeWaited)
{
	if (!IsActive() || !IsStep(CurrentDodgeType))
		return;

	ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (!Character || !ASC || !DodgeMontage)
		return;

	// 2타는 1타 스텝 방향을 그대로 이어감 (앞스텝 → 앞구르기, 뒷스텝 → 뒷구르기)
	const bool bBackward = CurrentDodgeType == ELB_DodgeType::StepBackward;
	const ELB_DodgeType NextType = bBackward ? ELB_DodgeType::RollBackward : ELB_DodgeType::RollForward;

	const FLB_DodgeMotion& Motion = GetMotion(NextType);
	const int32 SectionIndex = DodgeMontage->GetSectionIndex(Motion.Section);
	if (SectionIndex == INDEX_NONE)
		return;

	CurrentDodgeType = NextType;

	// NormalAttack 콤보처럼 같은 몽타주에서 섹션만 전환 (ASC 경유라 몽타주 복제됨)
	MontageJumpToSection(Motion.Section);
	ASC->CurrentMontageSetPlayRate(DodgeMontage->GetSectionLength(SectionIndex) / GetMotionDuration(Motion));

	StartMove(Character, Motion, bBackward);
}

void ULB_GA_Dodge::StartMove(ACharacter* Character, const FLB_DodgeMotion& Motion, bool bBackward)
{
	// 스텝 이동 중이면 끊고 구르기 이동으로 교체
	if (MoveTask)
	{
		MoveTask->EndTask();
		MoveTask = nullptr;
	}

	// 방향: 뒤면 보는 방향 반대(방향 유지한 채 뒤로), 앞이면 입력(깊이축 포함) > 보는 방향
	const FVector Facing = GetFacingVector(Character);
	const FVector Input = GetInputDirection(Character);

	FVector Dir;
	if (bBackward)
	{
		Dir = -Facing;
	}
	else
	{
		Dir = Input.IsNearlyZero() ? Facing : Input;
	}
	Dir.Z = 0.f;
	Dir = Dir.GetSafeNormal();

	const float DashDistance = CachedDashDistance * Motion.DistanceScale;
	const float DashDuration = GetMotionDuration(Motion);

	// 벽 클램프
	const FVector Start = Character->GetActorLocation();
	FVector End = Start + Dir * DashDistance;

	const UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DodgeSweep), false, Character);
	if (GetWorld()->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECC_Pawn,
		FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(), Capsule->GetScaledCapsuleHalfHeight()), Params))
	{
		End = Start + Dir * FMath::Max(0.f, Hit.Distance - 1.f);
	}

	// CMC RootMotionSource (예측/보정 지원)
	MoveTask = UAbilityTask_ApplyRootMotionMoveToForce::ApplyRootMotionMoveToForce(
		this,                                       // OwningAbility
		NAME_None,                                  // TaskInstanceName
		End,                                        // TargetLocation
		DashDuration,                               // Duration
		false,                                      // bSetNewMovementMode
		MOVE_Walking,                               // MovementMode
		true,                                       // bRestrictSpeedToExpected
		nullptr,                                    // PathOffsetCurve
		ERootMotionFinishVelocityMode::SetVelocity, // VelocityOnFinishMode
		FVector::ZeroVector,                        // SetVelocityOnFinish
		0.f);                                       // ClampVelocityOnFinish
	if (!MoveTask)
		return;

	MoveTask->ReadyForActivation();
}

const FLB_DodgeMotion& ULB_GA_Dodge::GetMotion(ELB_DodgeType Type) const
{
	switch (Type)
	{
	case ELB_DodgeType::StepBackward: return StepBackwardMotion;
	case ELB_DodgeType::RollForward:  return RollForwardMotion;
	case ELB_DodgeType::RollBackward: return RollBackwardMotion;
	default:                          return StepForwardMotion;
	}
}

float ULB_GA_Dodge::GetMotionDuration(const FLB_DodgeMotion& Motion) const
{
	return FMath::Max(CachedDashDuration * Motion.DurationScale, KINDA_SMALL_NUMBER);
}

FVector ULB_GA_Dodge::GetFacingVector(const ACharacter* Character) const
{
	if (const ALB_PlayerCharacter* Player = Cast<ALB_PlayerCharacter>(Character))
	{
		return Player->GetFacing() == ELB_FacingDirection::Left ? -FVector::ForwardVector : FVector::ForwardVector;
	}

	return Character ? Character->GetActorForwardVector().GetSafeNormal2D() : FVector::ForwardVector;
}

FVector ULB_GA_Dodge::GetInputDirection(const ACharacter* Character) const
{
	const UCharacterMovementComponent* CMC = Character ? Character->GetCharacterMovement() : nullptr;
	if (!CMC)
		return FVector::ZeroVector;

	FVector Accel = CMC->GetCurrentAcceleration();
	Accel.Z = 0.f;
	return Accel.GetSafeNormal();
}

bool ULB_GA_Dodge::IsHoldingForward(const ACharacter* Character) const
{
	const FVector Input = GetInputDirection(Character);
	if (Input.IsNearlyZero())
		return false;

	return FVector::DotProduct(Input, GetFacingVector(Character)) > ForwardInputThreshold;
}

void ULB_GA_Dodge::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                              const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility,
                              bool bWasCancelled)
{
	// 태스크는 Super에서 정리됨. 다음 발동은 다시 스텝부터
	MoveTask = nullptr;
	CurrentDodgeType = ELB_DodgeType::StepBackward;

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void ULB_GA_Dodge::OnMontageFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void ULB_GA_Dodge::OnEndEvent(FGameplayEventData Payload)
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}
