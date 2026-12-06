#include "GAS/GA/LB_GA_BaseSkill.h"

#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Data/LB_DA_SkillInfo.h"
#include "Utility/LB_DamageType.h"
#include "Utility/LB_DamageUtility.h"
#include "Utility/LB_NativeGameplayTag.h"

ULB_GA_BaseSkill::ULB_GA_BaseSkill()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	// 컨벤션 행위별 태그 설정표 - 스킬
	SetAssetTags(FGameplayTagContainer(TAG_Ability_Skill));

	ActivationOwnedTags.AddTag(TAG_State_Action_Skill);
	ActivationOwnedTags.AddTag(TAG_State_Block_Move);
	ActivationOwnedTags.AddTag(TAG_State_Block_Jump);

	ActivationBlockedTags.AddTag(TAG_State_Action_Skill);
	ActivationBlockedTags.AddTag(TAG_State_Action_Dodge);
	ActivationBlockedTags.AddTag(TAG_State_Hit);
	ActivationBlockedTags.AddTag(TAG_State_Death);

	CancelAbilitiesWithTag.AddTag(TAG_Ability_Combo);
	CancelAbilitiesWithTag.AddTag(TAG_Ability_Sprint);

	BlockAbilitiesWithTag.AddTag(TAG_Ability_Combo);
	BlockAbilitiesWithTag.AddTag(TAG_Ability_Dodge);
}

void ULB_GA_BaseSkill::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                       const FGameplayAbilityActorInfo* ActorInfo,
                                       const FGameplayAbilityActivationInfo ActivationInfo,
                                       const FGameplayEventData* TriggerEventData)
{
	// 스태미나 소모 + 쿨타임 시작
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (SkillMontage)
	{
		// 몽타주의 LB Spawn Projectile 노티파이 대기. 몽타주보다 먼저 걸어야 첫 프레임 노티파이도 놓치지 않는다
		WaitProjectileSpawnEvent();

		UAbilityTask_PlayMontageAndWait* Task =
			UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, SkillMontage,
			                                                               MontagePlayRate);
		Task->OnCompleted.AddDynamic(this, &ThisClass::HandleMontageFinished);
		Task->OnBlendOut.AddDynamic(this, &ThisClass::HandleMontageFinished);
		Task->OnInterrupted.AddDynamic(this, &ThisClass::HandleMontageCancelled);
		Task->OnCancelled.AddDynamic(this, &ThisClass::HandleMontageCancelled);
		Task->ReadyForActivation();
	}
	else if (!bEndManually)
	{
		// 몽타주가 없는데 수동 종료도 아니면 바로 끝낸다 (GA가 안 끝나서 다음 발동이 막히는 것 방지)
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	OnSkillActivated(ActorInfo);
}

float ULB_GA_BaseSkill::GetDamageMultiplier() const
{
	const ULB_DA_SkillInfo* Info = Cast<ULB_DA_SkillInfo>(GetCurrentSourceObject());

	float Percent = 0.f;
	if (Info && Info->GetDamagePercent(GetSkillLevel(), Percent))
	{
		return Percent * 0.01f;
	}
	return 1.f;
}

void ULB_GA_BaseSkill::GetProjectileDamageParams(TSubclassOf<UGameplayEffect>& OutFallbackEffect,
                                                 float& OutEffectLevel, float& OutExtraMultiplier) const
{
	OutFallbackEffect = DamageEffectClass;
	OutEffectLevel = GetSkillLevel();
	OutExtraMultiplier = GetDamageMultiplier();
}

void ULB_GA_BaseSkill::ApplyDamageTo(AActor* Target, const FHitResult& HitResult)
{
	if (!Target || !HasAuthority(&CurrentActivationInfo))
		return;

	// 배율 1 x 스킬 레벨 배율. GE가 비어 있으므로 DamageEffectClass 사용
	const FLB_DamageType DefaultHitDamage;
	LBDamageUtility::ApplyHitDamage(GetAbilitySystemComponentFromActorInfo(), Target, DefaultHitDamage,
	                                DamageEffectClass, GetSkillLevel(), GetDamageMultiplier(), HitResult,
	                                GetAvatarActorFromActorInfo(), this);
}

void ULB_GA_BaseSkill::HandleMontageFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void ULB_GA_BaseSkill::HandleMontageCancelled()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}