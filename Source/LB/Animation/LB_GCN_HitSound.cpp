// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/LB_GCN_HitSound.h"

#include "Subsystem/LB_SoundSubsystem.h"
#include "Utility/LB_NativeGameplayTag.h"

bool ULB_GCN_HitSound::OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const
{
	if (!IsValid(MyTarget))
		return false;

	ULB_SoundSubsystem* SoundSubsystem = ULB_SoundSubsystem::Get(MyTarget);
	if (!SoundSubsystem)
		return false;

	FGameplayTag SoundTag = Parameters.AggregatedSourceTags.First();
	if (!SoundTag.IsValid())
	{
		SoundTag = TAG_Sound_SFX_Hit;
	}

	const FVector Location = Parameters.Location.IsNearlyZero() ? MyTarget->GetActorLocation() : FVector(Parameters.Location);
	return SoundSubsystem->PlaySFX(SoundTag, Location);
}
