// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayCueNotify_Static.h"
#include "LB_GCN_HitSound.generated.h"

/**
 * 타격음 + 히트 이펙트 Cue (Burst). 서버의 LBDamageUtility가 피격 대상 ASC에서 Execute하면 각 클라(리슨 서버 포함)에서 OnExecute가 불린다.
 * - 사운드 태그 = Parameters.AggregatedSourceTags 첫 번째 (FLB_DamageType::HitSoundTag, 비어 있으면 Sound.Hit)
 * - 히트 이펙트 = Parameters.SourceObject (ULB_DA_HitVFXInfo, 없으면 재생 안 함), 방향 = Parameters.Normal
 * - 추가 히트 이펙트 = RawMagnitude / NormalizedMagnitude에 담긴 각도 수만큼 더 재생 (LBDamageUtility::UnpackExtraHitDirections)
 * - 위치 = Parameters.Location (명중 지점, 없으면 맞은 대상 위치)
 * Cue 태그(GameplayCue.HitSound)는 C++에서 넣지 말고 BP 자식(BP_LB_GCN_HitSound) Class Defaults에서 지정.
 */
UCLASS()
class LB_API ULB_GCN_HitSound : public UGameplayCueNotify_Static
{
	GENERATED_BODY()

public:
	virtual bool OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const override;
};
