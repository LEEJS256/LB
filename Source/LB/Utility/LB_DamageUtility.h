#pragma once

#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"

class AActor;
class UAbilitySystemComponent;
class UGameplayEffect;
struct FHitResult;
struct FLB_DamageType;

/**
 * 피해 적용 공용 함수. 근접 판정(NormalAttack / MonsterMeleeAttack), 투사체, 스킬이 모두 이 경로를 쓴다.
 * 피해량 계산은 피해 GE에 붙은 ULB_ExecCalc_Damage가 하고, 여기서는 대상 검사 + 배율 전달 + GE 적용만 한다.
 * 파괴 오브젝트(TryBreak) 처리는 공격 주체마다 규칙이 달라서 호출 쪽에서 먼저 처리한다.
 * 서버에서만 호출할 것.
 */
namespace LBDamageUtility
{
	/** Health 어트리뷰트 보유 / 사망 아님 / 팀 다름 을 모두 만족하면 true. LogContext는 경고 로그용 */
	LB_API bool CanApplyDamage(const UAbilitySystemComponent* SourceASC, const UAbilitySystemComponent* TargetASC,
							   const UObject* LogContext);

	/**
	 * 피해 GE + 추가 GE를 대상에게 적용. 실제로 적용했으면 true
	 * @param HitDamage       판정 구간/노티파이의 피해 설정
	 * @param FallbackEffect  HitDamage에 GE가 없을 때 쓸 GA 기본 GE
	 * @param EffectLevel     GE 레벨 (스킬 레벨, 평타는 1)
	 * @param ExtraMultiplier HitDamage 배율에 곱할 값 (스킬 레벨 배율, 평타는 1)
	 * @param EffectCauser    Context의 EffectCauser (근접은 Avatar, 투사체는 투사체 액터)
	 * @param bAllowFrontalGuard  true면 대상의 활성 방패 반격(ULB_GA_MonsterShieldCounter)이 정면 방어를 승인할 때
	 *                            그 배율을 곱하고 피격 세기를 None으로 보낸다. 기본 근접공격만 true로 넘긴다
	 */
	LB_API bool ApplyHitDamage(UAbilitySystemComponent* SourceASC, AActor* TargetActor,
							   const FLB_DamageType& HitDamage, TSubclassOf<UGameplayEffect> FallbackEffect,
							   float EffectLevel, float ExtraMultiplier, const FHitResult& HitResult,
							   AActor* EffectCauser, const UObject* LogContext, bool bAllowFrontalGuard = false);
}