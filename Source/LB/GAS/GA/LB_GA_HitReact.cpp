// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/GA/LB_GA_HitReact.h"

#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Subsystem/LB_CameraSubsystem.h"
#include "Utility/LB_NativeGameplayTag.h"

ULB_GA_HitReact::ULB_GA_HitReact()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	// 피격은 서버가 확정. 플레이어는 본인 클라에서도 같이 돌아서 이동 차단/쉐이크가 바로 반영됨
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerInitiated;

	// 경직 중 또 맞으면 기존 것을 끝내고 처음부터 다시
	bRetriggerInstancedAbility = true;

	SetAssetTags(FGameplayTagContainer(TAG_Ability_HitReact));

	// Event.Hit.Light / Heavy 모두 부모 태그 Event.Hit로 트리거됨
	FAbilityTriggerData Trigger;
	Trigger.TriggerTag = TAG_Event_Hit;
	Trigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(Trigger);

	// State.Hit / Block.Move / Block.Jump는 ActivationOwnedTags 대신 서버가 Loose 태그(TagOnly 복제, GA_Death와 같은 방식)로 관리 (AddHitStateTags)

	ActivationBlockedTags.AddTag(TAG_State_Death);

	// 맞으면 하던 행동 취소
	CancelAbilitiesWithTag.AddTag(TAG_Ability_Combo);
	CancelAbilitiesWithTag.AddTag(TAG_Ability_Skill);
	CancelAbilitiesWithTag.AddTag(TAG_Ability_Dodge);
	CancelAbilitiesWithTag.AddTag(TAG_Ability_Sprint);
	CancelAbilitiesWithTag.AddTag(TAG_Ability_Monster_Attack_Melee);
	CancelAbilitiesWithTag.AddTag(TAG_Ability_Monster_Attack_Skill);

	// 몬스터 근접공격 GA는 ActivationBlockedTags에 State.Hit이 없어서 여기서 막는다
	// (플레이어 GA는 각자 ActivationBlockedTags의 State.Hit으로 막음)
	BlockAbilitiesWithTag.AddTag(TAG_Ability_Monster_Attack_Melee);
	BlockAbilitiesWithTag.AddTag(TAG_Ability_Monster_Attack_Skill);

	LightHitSections = { TEXT("Hit_01"), TEXT("Hit_02"), TEXT("Hit_03") };
	HeavyHitSections = { TEXT("KnockBack_01"), TEXT("KnockBack_04") };

	LightCameraShakeTag = TAG_CameraShake_Hit;
	HeavyCameraShakeTag = TAG_CameraShake_HeavyHit;
}

void ULB_GA_HitReact::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                      const FGameplayAbilityActorInfo* ActorInfo,
                                      const FGameplayAbilityActivationInfo ActivationInfo,
                                      const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	AActor* Avatar = GetAvatarActorFromActorInfo();
	if (!Avatar)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// 상태 태그는 서버가 붙이고 클라로 복제 (클라는 붙이지 않음)
	AddHitStateTags();

	// 세기: Event.Hit.Heavy면 강피격, 그 외(Light, 태그 없음)는 약피격
	const bool bHeavy = TriggerEventData && TriggerEventData->EventTag.MatchesTagExact(TAG_Event_Hit_Heavy);

	// 서버가 정한 랜덤 값. 이벤트 없이 발동된 경우만 로컬 랜덤
	const float RandomValue = TriggerEventData ? TriggerEventData->EventMagnitude : FMath::FRand();

	// 공격자가 있는 쪽 (+1 오른쪽 / -1 왼쪽). 알 수 없으면 앞에서 맞은 걸로 처리
	float SourceSideX = GetFacingDirectionX();
	if (const AActor* Source = FindHitSource(TriggerEventData))
	{
		const float DeltaX = Source->GetActorLocation().X - Avatar->GetActorLocation().X;
		if (!FMath::IsNearlyZero(DeltaX))
		{
			SourceSideX = DeltaX > 0.f ? 1.f : -1.f;
		}
	}

	// 공격자 반대쪽으로 밀림 (강피격은 위로 날아감)
	if (bHeavy)
	{
		ApplyKnockback(-SourceSideX, HeavyKnockbackStrength, HeavyKnockbackUpward);
	}
	else
	{
		ApplyKnockback(-SourceSideX, LightKnockbackStrength, 0.f);
	}

	// 본인 화면에서만 (PlayShakeForActor가 IsLocallyControlled 확인, 서버/몬스터는 무시됨)
	const FGameplayTag ShakeTag = bHeavy ? HeavyCameraShakeTag : LightCameraShakeTag;
	if (ShakeTag.IsValid())
	{
		ULB_CameraSubsystem::PlayShakeForActor(Avatar, ShakeTag);
	}

	// 안전장치 타이머: 몽타주가 루프/홀드로 안 끝나도 경직이 풀리게
	const float MaxDuration = bHeavy ? MaxHeavyDuration : MaxLightDuration;
	if (MaxDuration > 0.f)
	{
		UAbilityTask_WaitDelay* SafetyTask = UAbilityTask_WaitDelay::WaitDelay(this, MaxDuration);
		SafetyTask->OnFinish.AddDynamic(this, &ThisClass::OnMontageFinished);
		SafetyTask->ReadyForActivation();
	}

	// 경직 시간: 끝나면 조작 해제 (몽타주보다 짧게 잡아서 빨리 반격/회피 가능)
	const float StunDuration = bHeavy ? HeavyStunDuration : LightStunDuration;
	if (StunDuration > 0.f)
	{
		UAbilityTask_WaitDelay* StunTask = UAbilityTask_WaitDelay::WaitDelay(this, StunDuration);
		StunTask->OnFinish.AddDynamic(this, &ThisClass::OnStunFinished);
		StunTask->ReadyForActivation();
	}

	const FName Section = PickSection(bHeavy ? HeavyHitSections : LightHitSections, RandomValue);

	// 강피격: 땅에 닿으면 착지 섹션으로. 시작 섹션이 착지 섹션 자체면 대기 안 함
	bWaitingForLand = false;
	if (bHeavy && !HeavyLandSection.IsNone() && Section != HeavyLandSection && HitReactMontage
		&& HitReactMontage->IsValidSectionName(HeavyLandSection))
	{
		if (ACharacter* Character = Cast<ACharacter>(Avatar))
		{
			Character->LandedDelegate.AddUniqueDynamic(this, &ThisClass::OnAvatarLanded);
			BoundCharacter = Character;
			bWaitingForLand = true;
		}
	}

	if (HitReactMontage && !Section.IsNone())
	{
		UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
			this, NAME_None, HitReactMontage, MontagePlayRate, Section);
		if (!MontageTask)
		{
			EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
			return;
		}

		MontageTask->OnCompleted.AddDynamic(this, &ThisClass::OnMontageFinished);
		MontageTask->OnBlendOut.AddDynamic(this, &ThisClass::OnMontageFinished);
		MontageTask->OnInterrupted.AddDynamic(this, &ThisClass::OnMontageCancelled);
		MontageTask->OnCancelled.AddDynamic(this, &ThisClass::OnMontageCancelled);
		MontageTask->ReadyForActivation();

		// 약피격(또는 링크 안 따르는 강피격)은 고른 섹션 하나만 재생하고 끝낸다
		// 몽타주의 섹션 링크(Hit_01 → Hit_02 …)를 끊어 두지 않아도 다음 섹션으로 넘어가지 않음. ASC 경로라 다른 클라에도 복제됨
		const bool bStopAtSectionEnd = !bHeavy || !bHeavyFollowSectionLinks;
		UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
		if (bStopAtSectionEnd && ASC && ASC->GetCurrentMontage() == HitReactMontage)
		{
			ASC->CurrentMontageSetNextSectionName(Section, NAME_None);
		}
		return;
	}

	// 몽타주/섹션이 없으면 정해진 시간만큼만 경직
	UAbilityTask_WaitDelay* DelayTask = UAbilityTask_WaitDelay::WaitDelay(this, FallbackStunDuration);
	DelayTask->OnFinish.AddDynamic(this, &ThisClass::OnMontageFinished);
	DelayTask->ReadyForActivation();
}

void ULB_GA_HitReact::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                 const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility,
                                 bool bWasCancelled)
{
	// 재발동(연속 피격)·취소·정상 종료 모든 경로에서 착지 구독 해제 + 상태 태그 제거
	UnbindLanded();
	RemoveHitStateTags();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void ULB_GA_HitReact::AddHitStateTags()
{
	if (bHitStateTagsApplied || !HasAuthority(&CurrentActivationInfo))
		return;

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (!ASC)
		return;

	ASC->AddLooseGameplayTag(TAG_State_Hit, 1, EGameplayTagReplicationState::TagOnly);
	ASC->AddLooseGameplayTag(TAG_State_Block_Move, 1, EGameplayTagReplicationState::TagOnly);
	ASC->AddLooseGameplayTag(TAG_State_Block_Jump, 1, EGameplayTagReplicationState::TagOnly);
	bHitStateTagsApplied = true;
}

void ULB_GA_HitReact::RemoveHitStateTags()
{
	if (!bHitStateTagsApplied)
		return;

	bHitStateTagsApplied = false;

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (!ASC)
		return;

	ASC->RemoveLooseGameplayTag(TAG_State_Hit, 1, EGameplayTagReplicationState::TagOnly);
	ASC->RemoveLooseGameplayTag(TAG_State_Block_Move, 1, EGameplayTagReplicationState::TagOnly);
	ASC->RemoveLooseGameplayTag(TAG_State_Block_Jump, 1, EGameplayTagReplicationState::TagOnly);
}

void ULB_GA_HitReact::OnAvatarLanded(const FHitResult& Hit)
{
	if (!IsActive() || !bWaitingForLand)
		return;

	bWaitingForLand = false;
	UnbindLanded();

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (!ASC || ASC->GetCurrentMontage() != HitReactMontage)
		return;

	// ASC 경로라 다른 클라에도 섹션 점프가 복제됨. 착지 섹션이 끝나면 몽타주 종료 → EndAbility
	ASC->CurrentMontageJumpToSection(HeavyLandSection);
	ASC->CurrentMontageSetNextSectionName(HeavyLandSection, NAME_None);
}

void ULB_GA_HitReact::UnbindLanded()
{
	if (ACharacter* Character = BoundCharacter.Get())
	{
		Character->LandedDelegate.RemoveDynamic(this, &ThisClass::OnAvatarLanded);
	}
	BoundCharacter.Reset();
}

FName ULB_GA_HitReact::PickSection(const TArray<FName>& Sections, float RandomValue) const
{
	if (!HitReactMontage)
		return NAME_None;

	TArray<FName, TInlineAllocator<4>> Valid;
	for (const FName& Name : Sections)
	{
		if (!Name.IsNone() && HitReactMontage->IsValidSectionName(Name))
		{
			Valid.Add(Name);
		}
	}

	if (Valid.Num() == 0)
		return NAME_None;

	// RandomValue 0~1 → 인덱스. 1.0이 와도 마지막 인덱스로
	const int32 Index = FMath::Clamp(FMath::FloorToInt(RandomValue * Valid.Num()), 0, Valid.Num() - 1);
	return Valid[Index];
}

const AActor* ULB_GA_HitReact::FindHitSource(const FGameplayEventData* TriggerEventData) const
{
	if (!TriggerEventData)
		return nullptr;

	if (const AActor* Causer = Cast<AActor>(TriggerEventData->OptionalObject.Get()))
		return Causer;

	// 플레이어 Instigator는 PlayerState라 위치가 의미 없음 → Pawn일 때만 사용
	if (const APawn* InstigatorPawn = Cast<APawn>(TriggerEventData->Instigator.Get()))
		return InstigatorPawn;

	return TriggerEventData->ContextHandle.GetEffectCauser();
}

void ULB_GA_HitReact::ApplyKnockback(float DirectionX, float Strength, float Upward) const
{
	if (Strength <= 0.f && Upward <= 0.f)
		return;

	ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	if (!Character)
		return;

	// AI 몬스터는 경로 이동이 넉백 속도를 덮어쓰지 않도록 이동 명령을 멈춘다 (서버)
	AController* Controller = Character->GetController();
	if (Controller && !Controller->IsPlayerController())
	{
		Controller->StopMovement();
	}

	// 서버와 본인 클라 양쪽에서 같은 값으로 호출 → 위치 보정 최소화
	const FVector LaunchVelocity(DirectionX * Strength, 0.f, Upward);
	Character->LaunchCharacter(LaunchVelocity, true, Upward > 0.f);
}

void ULB_GA_HitReact::OnStunFinished()
{
	if (!bKeepAnimAfterRecover)
	{
		// 피격 모션은 bStopWhenAbilityEnds로 블렌드 아웃되며 끝남
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
		return;
	}

	// 모션은 이어서 재생하고 State.Hit / Block.Move / Block.Jump만 해제 (서버에서만 실제로 동작)
	RemoveHitStateTags();
}

void ULB_GA_HitReact::OnMontageFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void ULB_GA_HitReact::OnMontageCancelled()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}
