// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/GA/LB_GA_MonsterAttackSkill.h"

#include "GameplayEffect.h"
#include "LB.h"
#include "Utility/LB_NativeGameplayTag.h"

ULB_GA_MonsterAttackSkill::ULB_GA_MonsterAttackSkill()
{
	// 부모의 InstancedPerActor·ServerOnly, 공격/이동·회전 차단 ActivationOwnedTags, 사망·공격 중 차단을 그대로 사용
	// 기본공격 계약 태그(Ability.Monster.Attack.Melee)를 대체해 정확 일치 조회에서 제외되도록 한다
	SetAssetTags(FGameplayTagContainer(TAG_Ability_Monster_Attack_Skill));
}

bool ULB_GA_MonsterAttackSkill::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	// 쿨타임 없는 전용 스킬은 기본공격처럼 연속 사용될 수 있으므로 설정 오류로 보고 거부
	if (!HasValidCooldownConfig())
	{
		return false;
	}

	// Super 체인(UGameplayAbility::CanActivateAbility)의 CheckCooldown이 소유 ASC의 쿨타임 태그를 검사
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

bool ULB_GA_MonsterAttackSkill::HasValidCooldownConfig() const
{
	const UGameplayEffect* CooldownGE = GetCooldownGameplayEffect();
	const FGameplayTagContainer* CooldownTags = GetCooldownTags();

	bool bValid = CooldownGE && CooldownGE->DurationPolicy == EGameplayEffectDurationType::HasDuration
		&& CooldownTags && !CooldownTags->IsEmpty();

	if (bValid)
	{
		// 공용 부모 태그를 쓰면 다른 스킬까지 막히므로 스킬마다 고유한 Cooldown.Monster.* 하위 태그만 허용
		for (const FGameplayTag& Tag : *CooldownTags)
		{
			if (!Tag.MatchesTag(TAG_Cooldown_Monster) || Tag.MatchesTagExact(TAG_Cooldown_Monster))
			{
				bValid = false;
				break;
			}
		}
	}

	if (!bValid && !bWarnedInvalidCooldown)
	{
		bWarnedInvalidCooldown = true;
		UE_LOG(LogLB, Warning, TEXT("%s: 전용 스킬은 HasDuration 쿨타임 GE와 Cooldown.Monster 하위의 고유 쿨타임 태그가 필요합니다. (GE: %s)"),
			*GetClass()->GetName(), *GetNameSafe(CooldownGE));
	}

	return bValid;
}
