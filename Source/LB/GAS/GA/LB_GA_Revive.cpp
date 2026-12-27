// LB_GA_Revive.cpp
#include "LB_GA_Revive.h"

#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Controller/LB_MonsterAIController.h"
#include "GAS/Attribute/LB_AttributeSet.h"
#include "Utility/LB_NativeGameplayTag.h"

ULB_GA_Revive::ULB_GA_Revive()
{
	InstancingPolicy   = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerInitiated;

	SetAssetTags(FGameplayTagContainer(TAG_Ability_Revive));

	FAbilityTriggerData Trigger;
	Trigger.TriggerTag    = TAG_Event_Revive;
	Trigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(Trigger);

	// 일어나는 동안: 이동/점프/회전 차단 + 무적 (EndAbility에서 자동 제거)
	ActivationOwnedTags.AddTag(TAG_State_Block_Move);
	ActivationOwnedTags.AddTag(TAG_State_Block_Jump);
	ActivationOwnedTags.AddTag(TAG_State_Block_Rotate);
	ActivationOwnedTags.AddTag(TAG_State_Invincible);

	// 사망 몽타주 도중에 부활해도 GA_Death를 정리
	CancelAbilitiesWithTag.AddTag(TAG_Ability_Death);

	// State.Death 상태에서 발동해야 하므로 ActivationBlockedTags에 Death를 넣지 않는다
}

void ULB_GA_Revive::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (HasAuthority(&ActivationInfo))
		ApplyRevive_Server();

	if (GetUpMontage)
	{
		UAbilityTask_PlayMontageAndWait* Task =
			UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
				this, NAME_None, GetUpMontage, 1.f, NAME_None, /*bStopWhenAbilityEnds*/ true);
		Task->OnCompleted.AddDynamic(this, &ThisClass::OnGetUpFinished);
		Task->OnBlendOut.AddDynamic(this, &ThisClass::OnGetUpFinished);
		Task->OnInterrupted.AddDynamic(this, &ThisClass::OnGetUpFinished);
		Task->OnCancelled.AddDynamic(this, &ThisClass::OnGetUpFinished);
		Task->ReadyForActivation();
		return;
	}

	UAbilityTask_WaitDelay* Wait = UAbilityTask_WaitDelay::WaitDelay(this, GetUpDuration);
	Wait->OnFinish.AddDynamic(this, &ThisClass::OnGetUpFinished);
	Wait->ReadyForActivation();
}

void ULB_GA_Revive::ApplyRevive_Server()
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (!ASC)
		return;

	// 1) 체력 먼저 채운다 (Death 태그가 빠진 순간 체력 0인 프레임이 없도록)
	if (const ULB_AttributeSet* Set = ASC->GetSet<ULB_AttributeSet>())
	{
		const float NewHealth = FMath::Max(1.f, Set->GetMaxHealth() * ReviveHealthRatio);
		ASC->SetNumericAttributeBase(ULB_AttributeSet::GetHealthAttribute(), NewHealth);
	}

	// 2) State.Death 제거. GA_Death가 AddLooseGameplayTag(TagOnly)로 붙였으니 같은 방식으로 뗀다
	//    → 모든 클라에 복제 → ALB_CharacterBase::OnDeadTagChanged가 이동/충돌을 되돌림
	//    → ULB_ReviveComponent / ULB_EmergencyComponent가 게이지 정리
	ASC->RemoveLooseGameplayTag(TAG_State_Death, 1, EGameplayTagReplicationState::TagOnly);

	// 3) 일어난 뒤 추가 무적
	if (PostReviveEffect)
	{
		const FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(PostReviveEffect, GetAbilityLevel());
		if (Spec.IsValid())
			ApplyGameplayEffectSpecToOwner(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, Spec);
	}

	// 4) 타깃이 없어 대기 중인 몬스터가 다시 이 플레이어를 찾도록
	ALB_MonsterAIController::NotifyPlayerAvailable(ASC->GetWorld());
}

void ULB_GA_Revive::OnGetUpFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}
