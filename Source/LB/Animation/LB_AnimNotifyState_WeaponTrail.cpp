// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/LB_AnimNotifyState_WeaponTrail.h"

#include "Equipment/LB_Equipment.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Components/SkeletalMeshComponent.h"


void ULB_AnimNotifyState_WeaponTrail::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	ForEachWeapon(MeshComp, [](ALB_Equipment* Weapon) { Weapon->StartTrail(); });
}



void ULB_AnimNotifyState_WeaponTrail::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	ForEachWeapon(MeshComp, [](ALB_Equipment* Weapon) { Weapon->StopTrail(); });
}



void ULB_AnimNotifyState_WeaponTrail::ForEachWeapon(USkeletalMeshComponent* MeshComp,
	TFunctionRef<void(ALB_Equipment*)> Func) const
{
	if (!MeshComp || !MeshComp->GetOwner())
	{
		return;
	}

	if (MeshComp->GetWorld()->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	TArray<AActor*> Attached;
	MeshComp->GetOwner()->GetAttachedActors(Attached);

	for (AActor* Actor : Attached)
	{
		ALB_Equipment* Weapon = Cast<ALB_Equipment>(Actor);
		if (!Weapon)
		{
			continue;
		}

		if (WeaponSlotTag.IsValid() && !Weapon->GetSlotTag().MatchesTagExact(WeaponSlotTag))
		{
			continue;
		}

		Func(Weapon);
	}
}
