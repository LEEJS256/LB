// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GAS/GA/LB_GameplayAbility.h"
#include "Utility/LB_DamageType.h"
#include "LB_GA_NormalAttack.generated.h"

class UAnimMontage;
class UGameplayEffect;
class ULB_MeleeHitboxComponent;

/**
 * 기본 공격 Ability. Attack Montage 재생 수명 동안 공격/방향 잠금/이동 차단 태그를 부여한다.
 * 활성 중 서버에서 MeleeHitbox 명중을 구독해 LBDamageUtility로 피해 GE를 적용한다 (계산은 GE의 ULB_ExecCalc_Damage).
 * 몽타주에 LB Spawn Projectile 노티파이가 있으면 그 프레임에 투사체도 쏜다 (피해 레벨 1, 추가 배율 1).
 * 판정 타이밍과 콤보는 이 클래스의 범위가 아니다.
 */
UCLASS()
class LB_API ULB_GA_NormalAttack : public ULB_GameplayAbility
{
	GENERATED_BODY()

public:
	ULB_GA_NormalAttack();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	// 완료/Blend Out/Interrupt/Cancel 등 모든 종료 경로가 거치므로 여기서 근접 판정을 강제 종료
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	void ReserveNextSection(FName NextSection);
protected:
	// Ability BP의 Class Defaults에서 지정. AnimBP가 평가하는 Slot을 사용하는 Montage여야 함
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Attack")
	TObjectPtr<UAnimMontage> AttackMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Attack", meta = (ClampMin = "0.01"))
	float MontagePlayRate = 1.f;

	// Ability BP의 Class Defaults에서 GE_NormalAttackDamage 지정 (Executions에 ULB_ExecCalc_Damage)
	// 기본 GE. 판정 구간(MeleeHitWindow)/투사체 노티파이에 GE를 지정하면 그쪽을 사용
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Attack")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	// 평타 투사체: 기본 GE = DamageEffectClass, 레벨 1, 추가 배율 1
	virtual void GetProjectileDamageParams(TSubclassOf<UGameplayEffect>& OutFallbackEffect, float& OutEffectLevel,
	                                       float& OutExtraMultiplier) const override;

private:
	// 서버에서만 브로드캐스트되는 명중. 대상 ASC에 피해 Spec 적용
	UFUNCTION()
	void OnMeleeHit(AActor* HitActor, const FHitResult& HitResult, const FLB_DamageType& HitDamage);

	void UnbindMeleeHit();

	// 활성 중 OnMeleeHit을 구독한 판정 컴포넌트. EndAbility에서 해제
	TWeakObjectPtr<ULB_MeleeHitboxComponent> BoundHitbox;

	// 완료/Blend Out은 정상 종료, Interrupt/Cancel은 취소 종료로 처리
	UFUNCTION()
	void OnMontageFinished();

	UFUNCTION()
	void OnMontageCancelled();
};