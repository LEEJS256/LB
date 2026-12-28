// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GAS/GA/LB_GA_MonsterMeleeAttack.h"
#include "LB_GA_MonsterAttackSkill.generated.h"

/**
 * 몬스터 전용 공격 스킬 Ability. 기본 근접공격의 Montage·타격·종료 계약을 그대로 재사용하는 서버 전용 파생이다.
 * - Asset 태그는 Ability.Monster.Attack.Skill이므로 기본공격(Ability.Monster.Attack.Melee) 정확 일치 조회에 잡히지 않는다.
 * - CooldownGameplayEffectClass에 Duration GE를, 그 GrantedTags에 Cooldown.Monster 하위의 스킬 고유 태그를 설정해야 활성화된다.
 * - 쿨타임 검사는 GAS 기본(CheckCooldown)을 따르고, 기본 CommitAbility 성공 시 소유 ASC에 쿨타임 GE가 적용된다.
 *   Commit 전에 거부·종료되면 쿨타임을 소비하지 않으며, Commit 후 취소(피격·사망 등)돼도 시작된 쿨타임은 유지된다.
 */
UCLASS()
class LB_API ULB_GA_MonsterAttackSkill : public ULB_GA_MonsterMeleeAttack
{
	GENERATED_BODY()

public:
	ULB_GA_MonsterAttackSkill();

	// 기본공격 조건 + 유효한 쿨타임 설정을 요구. 쿨타임 진행 여부는 Super 체인의 GAS 기본 검사가 판단
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

private:
	// CooldownGameplayEffectClass가 HasDuration GE이고 GrantedTags가 모두 Cooldown.Monster의 (부모 자체가 아닌) 하위 태그인지
	bool HasValidCooldownConfig() const;

	// 잘못된 설정 경고를 한 번만 남기기 위한 플래그
	mutable bool bWarnedInvalidCooldown = false;
};
