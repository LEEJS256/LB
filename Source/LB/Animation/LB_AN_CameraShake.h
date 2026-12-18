// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "LB_AN_CameraShake.generated.h"

/**
 * 몽타주 특정 프레임에서 카메라 쉐이크 재생.
 * 몽타주는 모든 클라에서 돌지만 로컬 조종 Pawn일 때만 흔든다 (ULB_CameraSubsystem::PlayShakeForActor)
 */
UCLASS(meta = (DisplayName = "LB Camera Shake"))
class LB_API ULB_AN_CameraShake : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
						const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;

	// DA_CameraShake의 Presets 키 (예: CameraShake.Dodge)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CameraShake", meta = (Categories = "CameraShake"))
	FGameplayTag ShakeTag;

	// 프리셋 Scale에 곱하는 배율 (같은 쉐이크를 모션마다 세기만 다르게 쓸 때)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CameraShake", meta = (ClampMin = "0"))
	float ScaleMultiplier = 1.f;
};
