// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "LB_AN_PlaySound.generated.h"

/**
 * 몽타주 특정 프레임에서 효과음 재생 (휘두르기, 구르기, 발소리 등).
 * 몽타주는 모든 클라에서 돌기 때문에 각자 로컬로 재생하면 모두에게 들린다 → 복제/RPC 없음.
 * 사운드는 ULB_SoundSubsystem이 SoundData DT에서 태그로 찾는다 (에셋 교체는 DT에서만).
 */
UCLASS(meta = (DisplayName = "LB Play Sound"))
class LB_API ULB_AN_PlaySound : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
						const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;

	// SoundData DT 행 이름 (예: Sound.Swing.Sword). 없으면 부모 태그(Sound.Swing) 행 사용
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound", meta = (Categories = "Sound"))
	FGameplayTag SoundTag;

	// 소리가 날 위치. 비우면 Mesh 위치 (예: 무기 소켓 weapon_r)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	FName SocketName;

	// DT 행 볼륨에 곱하는 배율 (같은 소리를 모션마다 크기만 다르게 쓸 때)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound", meta = (ClampMin = "0"))
	float VolumeMultiplier = 1.f;
};
