// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/LB_GCN_HitSound.h"

#include "Data/LB_DA_HitVFXInfo.h"
#include "Subsystem/LB_SoundSubsystem.h"
#include "Utility/LB_DamageUtility.h"
#include "Utility/LB_NativeGameplayTag.h"

bool ULB_GCN_HitSound::OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const
{
	if (!IsValid(MyTarget))
		return false;

	const FVector Location = Parameters.Location.IsNearlyZero() ? MyTarget->GetActorLocation() : FVector(Parameters.Location);

	// 히트 이펙트. 사운드 재생 여부와 관계없이 먼저 처리
	if (const ULB_DA_HitVFXInfo* HitVFX = Cast<ULB_DA_HitVFXInfo>(Parameters.SourceObject.Get()))
	{
		HitVFX->SpawnHitVFX(MyTarget, Location, Parameters.Normal);

		// 노티파이의 ExtraSwingAngles만큼 추가 재생
		TArray<FVector> ExtraDirections;
		LBDamageUtility::UnpackExtraHitDirections(Parameters, ExtraDirections);
		for (const FVector& Direction : ExtraDirections)
		{
			HitVFX->SpawnHitVFX(MyTarget, Location, Direction);
		}
	}

	ULB_SoundSubsystem* SoundSubsystem = ULB_SoundSubsystem::Get(MyTarget);
	if (!SoundSubsystem)
		return false;

	FGameplayTag SoundTag = Parameters.AggregatedSourceTags.First();
	if (!SoundTag.IsValid())
	{
		SoundTag = TAG_Sound_SFX_Hit;
	}

	return SoundSubsystem->PlaySFX(SoundTag, Location);
}
