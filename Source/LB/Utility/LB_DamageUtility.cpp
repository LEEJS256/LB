#include "Utility/LB_DamageUtility.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GameplayEffect.h"
#include "GAS/Attribute/LB_AttributeSet.h"
#include "LB.h"
#include "Utility/LB_DamageType.h"
#include "Utility/LB_NativeGameplayTag.h"
#include "Utility/LB_TeamTagUtility.h"

namespace
{
	void ApplyEffect(UAbilitySystemComponent* SourceASC, UAbilitySystemComponent* TargetASC,
	                 TSubclassOf<UGameplayEffect> EffectClass, float EffectLevel, const FHitResult& HitResult,
	                 AActor* EffectCauser, bool bSetMultiplier, float Multiplier)
	{
		FGameplayEffectContextHandle Context = SourceASC->MakeEffectContext();
		if (EffectCauser)
		{
			Context.AddInstigator(SourceASC->GetOwnerActor(), EffectCauser);
		}
		Context.AddHitResult(HitResult, true);

		FGameplayEffectSpecHandle Spec = SourceASC->MakeOutgoingSpec(EffectClass, EffectLevel, Context);
		if (!Spec.IsValid())
			return;

		if (bSetMultiplier)
		{
			Spec.Data->SetSetByCallerMagnitude(TAG_Data_DamageMultiplier, Multiplier);
		}

		SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC);
	}
}

bool LBDamageUtility::CanApplyDamage(const UAbilitySystemComponent* SourceASC,
                                     const UAbilitySystemComponent* TargetASC, const UObject* LogContext)
{
	// ASC 또는 Health Attribute가 없는 Actor는 게임플레이 피해 대상이 아님
	if (!SourceASC || !TargetASC || !TargetASC->HasAttributeSetForAttribute(ULB_AttributeSet::GetHealthAttribute()))
		return false;

	// 이미 사망한 대상에게는 추가 피해를 적용하지 않음
	if (TargetASC->HasMatchingGameplayTag(TAG_State_Death))
		return false;

	// 팀의 단일 진실 소스는 ASC의 Team 태그. 팀을 판단할 수 없거나 같은 팀이면 피해 차단
	const FGameplayTag SourceTeam = LBTeamTagUtility::FindTeamTag(SourceASC);
	const FGameplayTag TargetTeam = LBTeamTagUtility::FindTeamTag(TargetASC);
	if (!SourceTeam.IsValid() || !TargetTeam.IsValid())
	{
		UE_LOG(LogLB, Warning, TEXT("%s: Missing Team tag (Source %s: %s, Target %s: %s). Skipping damage."),
		       *GetNameSafe(LogContext), *GetNameSafe(SourceASC->GetAvatarActor()), *SourceTeam.ToString(),
		       *GetNameSafe(TargetASC->GetAvatarActor()), *TargetTeam.ToString());
		return false;
	}

	return SourceTeam != TargetTeam;
}

bool LBDamageUtility::ApplyHitDamage(UAbilitySystemComponent* SourceASC, AActor* TargetActor,
                                     const FLB_DamageType& HitDamage, TSubclassOf<UGameplayEffect> FallbackEffect,
                                     float EffectLevel, float ExtraMultiplier, const FHitResult& HitResult,
                                     AActor* EffectCauser, const UObject* LogContext)
{
	if (!SourceASC || !IsValid(TargetActor))
		return false;

	// 판정 구간/노티파이에 GE가 지정돼 있으면 그걸 쓰고, 없으면 GA 기본 GE
	const TSubclassOf<UGameplayEffect> EffectClass = HitDamage.DamageEffectClass ? HitDamage.DamageEffectClass : FallbackEffect;
	if (!EffectClass)
	{
		UE_LOG(LogLB, Warning, TEXT("%s: DamageEffectClass is not set. Skipping damage to %s."),
		       *GetNameSafe(LogContext), *GetNameSafe(TargetActor));
		return false;
	}

	UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(TargetActor);
	if (!CanApplyDamage(SourceASC, TargetASC, LogContext))
		return false;

	// 피해량은 GE의 ULB_ExecCalc_Damage가 계산. 여기서는 배율만 넘긴다
	const float Multiplier = HitDamage.DamageMultiplier * ExtraMultiplier;
	ApplyEffect(SourceASC, TargetASC, EffectClass, EffectLevel, HitResult, EffectCauser, true, Multiplier);

	// 추가 GE (경직, 넉백, 디버프 등)
	for (const TSubclassOf<UGameplayEffect>& ExtraEffect : HitDamage.AdditionalEffects)
	{
		if (!ExtraEffect)
			continue;

		ApplyEffect(SourceASC, TargetASC, ExtraEffect, EffectLevel, HitResult, EffectCauser, false, 1.f);
	}

	return true;
}