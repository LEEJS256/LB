// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/LB_AN_CameraShake.h"

#include "Components/SkeletalMeshComponent.h"
#include "Subsystem/LB_CameraSubsystem.h"

void ULB_AN_CameraShake::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
								const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!MeshComp)
		return;

	// 로컬 조종 여부 체크는 PlayShakeForActor 안에서 (에디터 프리뷰 액터도 Pawn이 아니라 걸러짐)
	ULB_CameraSubsystem::PlayShakeForActor(MeshComp->GetOwner(), ShakeTag, ScaleMultiplier);
}

FString ULB_AN_CameraShake::GetNotifyName_Implementation() const
{
	if (!ShakeTag.IsValid())
		return TEXT("Camera Shake");

	return FString::Printf(TEXT("Shake: %s"), *ShakeTag.ToString());
}
