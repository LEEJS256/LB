// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "LB_GameInstance.generated.h"

/**
 * 
 */
UCLASS()
class LB_API ULB_GameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "LB|Data")
	TSoftObjectPtr<UDataTable> MasterItemTable;

	UPROPERTY(EditDefaultsOnly, Category = "LB|Data")
	TSoftObjectPtr<UDataTable> WeaponInfoTable;

	UPROPERTY(EditDefaultsOnly, Category = "LB|Data")
	TSoftObjectPtr<UDataTable> MasterSkillTable;

	// 전 직업 공용 경험치 테이블 (DT_LevelExp)
	UPROPERTY(EditDefaultsOnly, Category = "LB|Data", meta = (RequiredAssetDataTags = "RowStructure=/Script/LB.LB_DT_LevelExp"))
	TSoftObjectPtr<UDataTable> LevelExpTable;

	UPROPERTY(EditDefaultsOnly, Category = "LB|Data")
	TSoftObjectPtr<UDataTable> CameraShakeData;

	UPROPERTY(EditDefaultsOnly, Category = "LB|Data")
	TSoftObjectPtr<UDataTable> SoundData;
};
