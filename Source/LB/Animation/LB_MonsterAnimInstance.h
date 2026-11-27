// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "LB_MonsterAnimInstance.generated.h"

/**
 * 몬스터 공용 AnimBP Template의 부모 클래스.
 * 소유 몬스터의 기존 상태(Velocity, State.Death)만 읽어 AnimGraph 입력으로 제공한다.
 */
UCLASS()
class LB_API ULB_MonsterAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	// 소유 몬스터의 수평 속도 크기. 유효한 소유 몬스터가 없으면 0
	UPROPERTY(BlueprintReadOnly, Category = "LB|Monster")
	float GroundSpeed = 0.f;

	// 소유 몬스터의 State.Death 보유 여부. 유효한 소유 몬스터가 없으면 false
	UPROPERTY(BlueprintReadOnly, Category = "LB|Monster")
	bool bIsDead = false;
};
