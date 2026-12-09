// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayCueNotify_Static.h"
#include "LB_GCN_HitStop.generated.h"

/**
 * 히트스톱 Cue (Burst). 서버의 LBDamageUtility가 피격 대상 ASC에서 Execute하면 클라이언트마다 OnExecute가 불린다.
 * - MyTarget(맞은 캐릭터)과 Parameters.EffectCauser(때린 캐릭터, 투사체면 무시)를 ULB_HitStopSubsystem에 넘긴다.
 * - 시간 = Parameters.RawMagnitude (FLB_DamageType::HitStopDuration)
 * - 서버(데디/리슨/스탠드얼론)는 LBDamageUtility가 이미 직접 적용했으므로 여기서는 클라이언트만 처리한다.
 * Cue 태그(GameplayCue.HitStop)는 C++에서 넣지 말고 BP 자식(BP_LB_GCN_HitStop) Class Defaults에서 지정.
 */
UCLASS()
class LB_API ULB_GCN_HitStop : public UGameplayCueNotify_Static
{
	GENERATED_BODY()

public:
	virtual bool OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const override;
};
