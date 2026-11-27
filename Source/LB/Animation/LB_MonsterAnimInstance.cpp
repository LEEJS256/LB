// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/LB_MonsterAnimInstance.h"

#include "Character/Monster/LB_MonsterBase.h"

void ULB_MonsterAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	const ALB_MonsterBase* Monster = Cast<ALB_MonsterBase>(TryGetPawnOwner());
	if (!IsValid(Monster))
	{
		GroundSpeed = 0.f;
		bIsDead = false;
		return;
	}

	GroundSpeed = Monster->GetVelocity().Size2D();
	bIsDead = Monster->IsDead();
}
