#include "Utility/LB_DamageUtility.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GameFramework/Character.h"
#include "GameplayEffect.h"
#include "GAS/Attribute/LB_AttributeSet.h"
#include "GAS/GA/LB_GA_MonsterShieldCounter.h"
#include "LB.h"
#include "Subsystem/LB_HitStopSubsystem.h"
#include "Utility/LB_DamageType.h"
#include "Utility/LB_NativeGameplayTag.h"
#include "Utility/LB_TeamTagUtility.h"

namespace
{
	void ApplyEffect(UAbilitySystemComponent* SourceASC, UAbilitySystemComponent* TargetASC,
	                 TSubclassOf<UGameplayEffect> EffectClass, float EffectLevel, const FHitResult& HitResult,
	                 AActor* EffectCauser, bool bSetMultiplier, float Multiplier,
	                 ELB_HitReactType HitReactType = ELB_HitReactType::Light)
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
			// 피격 세기. AttributeSet이 피해 처리 후 읽어서 Event.Hit.Light / Heavy를 보낸다
			Spec.Data->SetSetByCallerMagnitude(TAG_Data_HitReact, static_cast<float>(HitReactType));
		}

		SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC);
	}

	/**
	 * 히트스톱. 서버는 여기서 바로 적용하고(몽타주 노티파이/루트모션 타이밍을 클라와 맞추기 위해),
	 * 클라이언트들은 GameplayCue.HitStop(ULB_GCN_HitStop)을 받아서 각자 적용한다.
	 * 근접은 EffectCauser가 공격자 캐릭터라 같이 멈추고, 투사체는 EffectCauser가 투사체라 맞은 쪽만 멈춘다.
	 */
	void TriggerHitStop(UAbilitySystemComponent* SourceASC, UAbilitySystemComponent* TargetASC, AActor* EffectCauser,
	                    float Duration)
	{
		if (Duration <= 0.f)
			return;

		AActor* Victim = TargetASC->GetAvatarActor();
		ACharacter* AttackerCharacter = Cast<ACharacter>(EffectCauser);

		if (ULB_HitStopSubsystem* HitStop = ULB_HitStopSubsystem::Get(Victim))
		{
			HitStop->ApplyHitStop(Victim, Duration);
			HitStop->ApplyHitStop(AttackerCharacter, Duration);
		}

		FGameplayCueParameters CueParams;
		CueParams.RawMagnitude = Duration;
		CueParams.Instigator = SourceASC->GetOwnerActor();
		CueParams.EffectCauser = EffectCauser;
		TargetASC->ExecuteGameplayCue(TAG_GameplayCue_HitStop, CueParams);
	}

	/**
	 * 타격음. 서버가 피격 대상 ASC에서 GameplayCue.HitSound를 Execute → 각 클라(리슨 서버 포함)의 ULB_GCN_HitSound가 재생.
	 * 사운드 태그는 AggregatedSourceTags에 실어 보낸다 (Cue 파라미터와 함께 복제됨)
	 */
	void TriggerHitSound(UAbilitySystemComponent* SourceASC, UAbilitySystemComponent* TargetASC, AActor* EffectCauser,
	                     const FHitResult& HitResult, const FGameplayTag& SoundTag)
	{
		const AActor* Victim = TargetASC->GetAvatarActor();
		if (!Victim)
			return;

		FGameplayCueParameters CueParams;
		CueParams.Instigator = SourceASC->GetOwnerActor();
		CueParams.EffectCauser = EffectCauser;
		// 오버랩 판정은 ImpactPoint가 비어 있을 수 있어서 대상 위치로 대체
		CueParams.Location = HitResult.ImpactPoint.IsNearlyZero() ? Victim->GetActorLocation() : FVector(HitResult.ImpactPoint);
		CueParams.AggregatedSourceTags.AddTag(SoundTag.IsValid() ? SoundTag : TAG_Sound_SFX_Hit);
		TargetASC->ExecuteGameplayCue(TAG_GameplayCue_HitSound, CueParams);
	}

	/**
	 * 대상 ASC에 가드 태그가 있고, 현재 실행 중인 방패 반격 인스턴스가 Attacker의 정면 타격을 승인하면 그 인스턴스를 반환.
	 * 태그만 있거나 실행이 승인하지 않으면 nullptr (기존 배율·피격 세기 유지)
	 */
	const ULB_GA_MonsterShieldCounter* FindApprovingFrontalGuard(UAbilitySystemComponent* TargetASC, const AActor* Attacker)
	{
		if (!TargetASC || !IsValid(Attacker) || !TargetASC->HasMatchingGameplayTag(TAG_State_Monster_Guarding))
			return nullptr;

		for (const FGameplayAbilitySpec& Spec : TargetASC->GetActivatableAbilities())
		{
			if (!Spec.IsActive() || !Cast<ULB_GA_MonsterShieldCounter>(Spec.Ability))
				continue;

			const ULB_GA_MonsterShieldCounter* Instance = Cast<ULB_GA_MonsterShieldCounter>(Spec.GetPrimaryInstance());
			if (Instance && Instance->ShouldReduceFrontalHit(Attacker))
				return Instance;
		}
		return nullptr;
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
                                     AActor* EffectCauser, const UObject* LogContext, bool bAllowFrontalGuard)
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

	// 무적(대쉬 등)이면 AttributeSet이 피해를 무시하므로 히트스톱도 걸지 않는다. 적용 전에 확인
	const bool bTargetInvincible = TargetASC->HasMatchingGameplayTag(TAG_State_Invincible);

	// 피해량은 GE의 ULB_ExecCalc_Damage가 계산. 여기서는 배율만 넘긴다
	float Multiplier = HitDamage.DamageMultiplier * ExtraMultiplier;
	ELB_HitReactType HitReactType = HitDamage.HitReactType;

	// 정면 방어: 명시적으로 허용된 호출(기본 근접공격)에서만, 가드 태그 + 활성 방패 반격 실행의 승인이 있을 때
	if (bAllowFrontalGuard)
	{
		if (const ULB_GA_MonsterShieldCounter* Guard = FindApprovingFrontalGuard(TargetASC, SourceASC->GetAvatarActor()))
		{
			Multiplier *= Guard->GetFrontalDamageMultiplier();
			// 피해는 주되 피격 리액션으로 준비 자세를 끊지 않는다
			HitReactType = ELB_HitReactType::None;
		}
	}

	ApplyEffect(SourceASC, TargetASC, EffectClass, EffectLevel, HitResult, EffectCauser, true, Multiplier,
	            HitReactType);

	// 추가 GE (경직, 넉백, 디버프 등)
	for (const TSubclassOf<UGameplayEffect>& ExtraEffect : HitDamage.AdditionalEffects)
	{
		if (!ExtraEffect)
			continue;

		ApplyEffect(SourceASC, TargetASC, ExtraEffect, EffectLevel, HitResult, EffectCauser, false, 1.f);
	}

	if (!bTargetInvincible)
	{
		TriggerHitStop(SourceASC, TargetASC, EffectCauser, HitDamage.HitStopDuration);
		TriggerHitSound(SourceASC, TargetASC, EffectCauser, HitResult, HitDamage.HitSoundTag);
	}

	return true;
}
