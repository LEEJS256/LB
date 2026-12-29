// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ActiveGameplayEffectHandle.h"
#include "GAS/GA/LB_GA_MonsterAttackSkill.h"
#include "LB_GA_MonsterShieldCounter.generated.h"

class UAbilitySystemComponent;
class UGameplayEffect;

/**
 * 방패 반격 전용 스킬. 준비 자세 구간(ULB_ANS_MonsterGuardWindow) 동안만 State.Monster.Guarding을 부여하고,
 * 이후 Montage의 기존 근접 Hitbox Notify로 밀치기를 한 번 처리한다(타격·피해·종료는 부모 계약 그대로).
 * - 방어 GE는 실행당 한 번만 적용하며 이번 실행이 적용한 핸들만 제거한다(NotifyEnd·EndAbility 모두 멱등).
 * - 정면 판정은 확정된 CombatDirectionX와 공격자까지의 XY 각도로 계산한다.
 */
UCLASS()
class LB_API ULB_GA_MonsterShieldCounter : public ULB_GA_MonsterAttackSkill
{
	GENERATED_BODY()

public:
	// 부모 조건 + 유효한 방어 GE 설정을 요구
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	// 서버·활성 실행에서 이번 실행 처음 호출될 때만 방어 GE를 적용하고 핸들을 기록. 적용 성공 시 true
	bool BeginGuardWindow();

	// 이번 실행이 기록한 방어 GE만 제거. 빈 핸들이면 아무것도 하지 않음(중복 호출 안전)
	void EndGuardWindow();

	// 방어 구간이 유효하고 Attacker가 확정된 바라보는 방향의 정면 반각 안(XY)에 있으면 true
	// 위치가 겹치거나(XY 거리 거의 0) 값이 유효하지 않으면 false
	bool ShouldReduceFrontalHit(const AActor* Attacker) const;

	// 정면 방어 성공 시 적용할 피해 배율 [0, 1]
	float GetFrontalDamageMultiplier() const;

protected:
	// Infinite GE. GrantedTags에 State.Monster.Guarding을 포함해야 한다. 수명은 Guard Window가 관리
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Guard")
	TSubclassOf<UGameplayEffect> GuardEffectClass;

	// 바라보는 방향 기준 정면으로 인정하는 반각(도)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Guard", meta = (ClampMin = "0.0", ClampMax = "180.0", UIMin = "0.0", UIMax = "180.0"))
	float FrontalHalfAngleDegrees = 60.f;

	// 정면 방어 시 받는 피해 배율
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Guard", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	float FrontalDamageMultiplier = 0.3f;

private:
	// GuardEffectClass가 Infinite이고 GrantedTags에 State.Monster.Guarding이 있는지
	bool HasValidGuardConfig() const;

	// 이번 실행이 적용한 방어 GE 핸들과 그 ASC
	FActiveGameplayEffectHandle GuardEffectHandle;
	TWeakObjectPtr<UAbilitySystemComponent> GuardEffectASC;

	// 이번 실행에서 이미 Begin을 처리했는지(실행당 한 번 적용)
	bool bGuardWindowConsumed = false;

	mutable bool bWarnedInvalidGuard = false;
};
