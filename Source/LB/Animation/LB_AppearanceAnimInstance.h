// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "LB_AppearanceAnimInstance.generated.h"

class ULB_AppearanceComponent;

/**
 * 외형용 ABP 두 개의 공통 부모. 값만 읽어 두고, 본 스케일은 AnimGraph의 Transform (Modify) Bone이 한다.
 * - ABP_LB_BodyShape: 몸 메시의 Post Process ABP. root = RootScale, upperarm_l/r = ArmScale, hand_l/r = HandScale
 * - ABP_LB_Hair: 헤어 메시용. Copy Pose From Mesh 다음에 헤어 첫 마디 본들 = HairScale
 * Modify Bone의 Scale Mode는 전부 Add to Existing (기존 스케일에 곱함).
 */
UCLASS()
class LB_API ULB_AppearanceAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	UPROPERTY(Transient, BlueprintReadOnly, Category = "LB|Appearance")
	FVector RootScale = FVector::OneVector;

	/** X가 팔 길이 방향이라 Y/Z만 키운다 */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "LB|Appearance")
	FVector ArmScale = FVector::OneVector;

	/** 팔 굵기가 손과 무기까지 내려오지 않게 되돌리는 값 */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "LB|Appearance")
	FVector HandScale = FVector::OneVector;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "LB|Appearance")
	FVector HairScale = FVector::OneVector;

private:
	TWeakObjectPtr<const ULB_AppearanceComponent> AppearanceComp;
};
