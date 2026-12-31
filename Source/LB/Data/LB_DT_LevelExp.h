// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "LB_DT_LevelExp.generated.h"

/**
 * 경험치 테이블 행 (DT_LevelExp, 전 직업 공용 1개). 로우 이름 = 레벨 ("1", "2", ...)
 * 다음 레벨 행이 없으면 그 레벨이 최대 레벨이다. 최대 레벨을 늘릴 때는 행만 추가한다.
 */
USTRUCT(BlueprintType)
struct LB_API FLB_DT_LevelExp : public FTableRowBase
{
	GENERATED_BODY()

	/** 이 레벨에서 다음 레벨로 가는 데 필요한 경험치 (누적 아님) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level", meta = (ClampMin = "1"))
	float ExpToNext = 100.f;

	/** 이 레벨이 되는 순간 주는 스킬 포인트 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level", meta = (ClampMin = "0"))
	int32 SkillPoints = 0;
};
