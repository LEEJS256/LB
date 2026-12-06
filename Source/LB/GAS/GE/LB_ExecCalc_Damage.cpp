#include "GAS/GE/LB_ExecCalc_Damage.h"

#include "AbilitySystemComponent.h"
#include "GAS/Attribute/LB_AttributeSet.h"
#include "Utility/LB_NativeGameplayTag.h"

namespace
{
	struct FLB_DamageStatics
	{
		DECLARE_ATTRIBUTE_CAPTUREDEF(Attack);
		DECLARE_ATTRIBUTE_CAPTUREDEF(Armor);

		FLB_DamageStatics()
		{
			// 시전자 공격력은 Spec 생성 시점 값, 대상 방어력은 적용 시점 값
			DEFINE_ATTRIBUTE_CAPTUREDEF(ULB_AttributeSet, Attack, Source, true);
			DEFINE_ATTRIBUTE_CAPTUREDEF(ULB_AttributeSet, Armor, Target, false);
		}
	};

	const FLB_DamageStatics& DamageStatics()
	{
		static FLB_DamageStatics Statics;
		return Statics;
	}
}

ULB_ExecCalc_Damage::ULB_ExecCalc_Damage()
{
	RelevantAttributesToCapture.Add(DamageStatics().AttackDef);
	RelevantAttributesToCapture.Add(DamageStatics().ArmorDef);
}

void ULB_ExecCalc_Damage::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
												 FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();

	FAggregatorEvaluateParameters EvalParams;
	EvalParams.SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	EvalParams.TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

	float Attack = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().AttackDef, EvalParams, Attack);

	float Armor = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().ArmorDef, EvalParams, Armor);

	// 판정 배율 x 스킬 레벨 배율. 호출 쪽(LBDamageUtility)이 넣어준다
	const float Multiplier = Spec.GetSetByCallerMagnitude(TAG_Data_DamageMultiplier, false, 1.f);

	const float Damage = FMath::Max(1.f, (Attack - Armor) * Multiplier);

	OutExecutionOutput.AddOutputModifier(
		FGameplayModifierEvaluatedData(ULB_AttributeSet::GetIncomingDamageAttribute(), EGameplayModOp::Additive,
									   Damage));
}