// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "LB_DT_LevelStat.generated.h"

/**
 * 직업별 스탯 테이블 행 (DT_LevelStat_Rogue 등, 직업마다 1개). 로우 이름 = 레벨 ("1", "2", ...)
 * 증가량이 아니라 그 레벨의 최종값을 적는다. 장비·버프 GE는 이 값 위에 더해진다.
 */
USTRUCT(BlueprintType)
struct LB_API FLB_DT_LevelStat : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level", meta = (ClampMin = "1"))
	float MaxHealth = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level", meta = (ClampMin = "0"))
	float MaxStamina = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level", meta = (ClampMin = "0"))
	float Attack = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level", meta = (ClampMin = "0"))
	float Armor = 5.f;
};
