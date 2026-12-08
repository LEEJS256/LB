// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "LB_DT_CameraShake.generated.h"

class UCameraShakeBase;

/**
 * 카메라 쉐이크 DT 행. 행 이름 = 쉐이크 태그 이름 (예: CameraShake.Dodge)
 * 정확히 일치하는 행이 없으면 부모 태그 순으로 찾는다 (CameraShake.Hit.Big → CameraShake.Hit)
 */
USTRUCT(BlueprintType)
struct FLB_DT_CameraShake : public FTableRowBase
{
	GENERATED_BODY()

	// 실제로 재생할 쉐이크 (BP_CS_xxx, 부모 CameraShakeBase + Root Shake Pattern)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shake")
	TSubclassOf<UCameraShakeBase> ShakeClass;

	// 기본 세기. 최종 세기 = Scale x AN/호출자 배율 x 옵션 세기
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shake", meta = (ClampMin = "0"))
	float Scale = 1.f;

	// 같은 태그를 이 시간(초) 안에 다시 요청하면 무시 (다단히트/노티파이 중복 방지)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shake", meta = (ClampMin = "0"))
	float MinInterval = 0.05f;

	// 같은 쉐이크가 재생 중이면 끊고 새로 시작 (false면 겹쳐서 재생)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shake")
	bool bStopPrevious = true;
};
 