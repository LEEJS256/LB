#include "Utility/LB_DamageUtility.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Data/LB_DA_HitVFXInfo.h"
#include "GameFramework/Character.h"
#include "GameplayEffect.h"
#include "GameplayEffectTypes.h"
#include "GAS/Attribute/LB_AttributeSet.h"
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

	// 각도 한 개를 1~361로 바꿔 담는다. 0은 비어 있음. 두 개를 묶어도 최대 131,043이라 float에서 정확히 유지된다
	constexpr int32 AngleCodeBase = 362;

	int32 EncodeAngle(const FVector& Direction)
	{
		const float Angle = FMath::RadiansToDegrees(FMath::Atan2(Direction.Z, Direction.X));
		return FMath::Clamp(FMath::RoundToInt32(Angle), -180, 180) + 181;
	}

	void DecodeAngles(float Packed, TArray<FVector>& OutDirections)
	{
		int32 Code = FMath::RoundToInt32(Packed);
		while (Code > 0)
		{
			const int32 AngleCode = Code % AngleCodeBase;
			Code /= AngleCodeBase;
			if (AngleCode == 0)
				continue;

			const float Rad = FMath::DegreesToRadians(static_cast<float>(AngleCode - 181));
			OutDirections.Add(FVector(FMath::Cos(Rad), 0.f, FMath::Sin(Rad)));
		}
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
	 * 타격음 + 히트 이펙트. 서버가 피격 대상 ASC에서 GameplayCue.HitSound를 Execute → 각 클라(리슨 서버 포함)의 ULB_GCN_HitSound가 재생.
	 * 사운드 태그 = AggregatedSourceTags, 히트 이펙트 DA = SourceObject, 타격 방향 = Normal (Cue 파라미터와 함께 복제됨)
	 * 추가 방향 = RawMagnitude / NormalizedMagnitude (PackExtraHitDirections)
	 * Cue를 따로 만들지 않는 이유: Execute Cue는 Unreliable Multicast라 한 액터에서 한 번에 2개까지만 전송된다(net.MaxRPCPerNetUpdate).
	 * HitStop + HitSound로 이미 2개라서 세 번째 Cue는 클라에서 누락될 수 있다
	 */
	void TriggerHitCue(UAbilitySystemComponent* SourceASC, UAbilitySystemComponent* TargetASC, AActor* EffectCauser,
	                   const FHitResult& HitResult, const FLB_DamageType& HitDamage, const FVector& HitDirection,
	                   TConstArrayView<FVector> ExtraHitDirections)
	{
		const AActor* Victim = TargetASC->GetAvatarActor();
		if (!Victim)
			return;

		FGameplayCueParameters CueParams;
		CueParams.Instigator = SourceASC->GetOwnerActor();
		CueParams.EffectCauser = EffectCauser;
		// 오버랩 판정은 ImpactPoint가 비어 있을 수 있어서 대상 위치로 대체
		CueParams.Location = HitResult.ImpactPoint.IsNearlyZero() ? Victim->GetActorLocation() : FVector(HitResult.ImpactPoint);
		CueParams.AggregatedSourceTags.AddTag(HitDamage.HitSoundTag.IsValid() ? HitDamage.HitSoundTag : TAG_Sound_SFX_Hit);

		if (HitDamage.HitVFX)
		{
			FVector Direction = HitDirection;
			if (Direction.IsNearlyZero())
			{
				const bool bToLeft = EffectCauser && EffectCauser->GetActorLocation().X > Victim->GetActorLocation().X;
				Direction = FVector(bToLeft ? -1.f : 1.f, 0.f, 0.f);
			}
			CueParams.Normal = Direction.GetSafeNormal();
			CueParams.SourceObject = HitDamage.HitVFX.Get();
			LBDamageUtility::PackExtraHitDirections(ExtraHitDirections, CueParams);
		}

		TargetASC->ExecuteGameplayCue(TAG_GameplayCue_HitSound, CueParams);
	}
}

void LBDamageUtility::PackExtraHitDirections(TConstArrayView<FVector> Directions, FGameplayCueParameters& OutParams)
{
	int32 Codes[MaxExtraHitDirections] = {};
	const int32 Num = FMath::Min(Directions.Num(), MaxExtraHitDirections);
	for (int32 i = 0; i < Num; ++i)
	{
		Codes[i] = EncodeAngle(Directions[i]);
	}

	OutParams.RawMagnitude = static_cast<float>(Codes[0] + Codes[1] * AngleCodeBase);
	OutParams.NormalizedMagnitude = static_cast<float>(Codes[2] + Codes[3] * AngleCodeBase);
}

void LBDamageUtility::UnpackExtraHitDirections(const FGameplayCueParameters& Params, TArray<FVector>& OutDirections)
{
	OutDirections.Reset();
	DecodeAngles(Params.RawMagnitude, OutDirections);
	DecodeAngles(Params.NormalizedMagnitude, OutDirections);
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
                                     AActor* EffectCauser, const UObject* LogContext, const FVector& HitDirection,
                                     TConstArrayView<FVector> ExtraHitDirections)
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
	const float Multiplier = HitDamage.DamageMultiplier * ExtraMultiplier;
	ApplyEffect(SourceASC, TargetASC, EffectClass, EffectLevel, HitResult, EffectCauser, true, Multiplier,
	            HitDamage.HitReactType);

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
		TriggerHitCue(SourceASC, TargetASC, EffectCauser, HitResult, HitDamage, HitDirection, ExtraHitDirections);
	}

	return true;
}
