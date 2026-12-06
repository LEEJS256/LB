#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectExecutionCalculation.h"
#include "LB_ExecCalc_Damage.generated.h"

/**
 * 공용 피해 계산. 피해 GE의 Executions에 넣어 사용한다 (GE에 Modifier는 두지 않음).
 *   최종 피해 = max(1, (시전자 Attack - 대상 Armor) x 배율)
 *   - Attack : 시전자, Spec 생성 시점 값 (Snapshot)
 *   - Armor  : 대상, 적용 시점 값
 *   - 배율   : SetByCaller Data.DamageMultiplier (없으면 1)
 *              = 판정 구간/노티파이의 배율 x 스킬 레벨 배율(DA_SkillInfo)
 * 결과는 IncomingDamage 메타 어트리뷰트에 더해지고, AttributeSet이 Health 차감을 처리한다.
 */
UCLASS()
class LB_API ULB_ExecCalc_Damage : public UGameplayEffectExecutionCalculation
{
	GENERATED_BODY()

public:
	ULB_ExecCalc_Damage();

	virtual void Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
										FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;
};