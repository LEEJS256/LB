#pragma once

#include "Containers/ArrayView.h"
#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"

class AActor;
class UAbilitySystemComponent;
class UGameplayEffect;
struct FGameplayCueParameters;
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
	 * @param HitDirection    타격 방향 (월드). 히트 이펙트 회전용. 0이면 EffectCauser → 대상의 좌우 방향
	 * @param ExtraHitDirections 히트 이펙트를 더 띄울 방향들 (월드). 최대 MaxExtraHitDirections개
	 */
	LB_API bool ApplyHitDamage(UAbilitySystemComponent* SourceASC, AActor* TargetActor,
							   const FLB_DamageType& HitDamage, TSubclassOf<UGameplayEffect> FallbackEffect,
							   float EffectLevel, float ExtraMultiplier, const FHitResult& HitResult,
							   AActor* EffectCauser, const UObject* LogContext,
							   const FVector& HitDirection = FVector::ZeroVector,
							   TConstArrayView<FVector> ExtraHitDirections = TConstArrayView<FVector>());

	/** 히트 Cue 하나에 실을 수 있는 추가 방향 수 (float 2개 x 각도 2개) */
	inline constexpr int32 MaxExtraHitDirections = 4;

	/**
	 * 추가 방향을 Cue 파라미터에 담기 / 꺼내기. 담는 쪽은 ApplyHitDamage, 꺼내는 쪽은 ULB_GCN_HitSound.
	 * Cue 파라미터에는 배열이 없어서 RawMagnitude, NormalizedMagnitude에 1도 단위 각도를 2개씩 묶어 담는다 (XZ 평면 각도만 유지)
	 */
	LB_API void PackExtraHitDirections(TConstArrayView<FVector> Directions, FGameplayCueParameters& OutParams);
	LB_API void UnpackExtraHitDirections(const FGameplayCueParameters& Params, TArray<FVector>& OutDirections);
}