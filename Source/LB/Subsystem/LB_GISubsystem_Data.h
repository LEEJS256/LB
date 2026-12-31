// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameplayTagContainer.h"
#include "Data/LB_DT_WeaponInformation.h"
#include "LB_GISubsystem_Data.generated.h"


class UDataTable;
class ULB_DA_ItemInfo;
struct FLB_DT_MasterItem;
struct FLB_DT_MasterSkill;
struct FLB_DT_LevelExp;

UCLASS()
class LB_API ULB_GISubsystem_Data : public UGameInstanceSubsystem
{

	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	
	const FLB_DT_MasterItem*		FindItemRow(FName ItemCode) const;
	const FLB_DT_WeaponInformation* FindWeaponRow(const FGameplayTag& WeaponTag) const;
	const FLB_DT_MasterSkill*		FindSkillRow(FName SkillCode) const;

	// 레벨 행. 없으면 nullptr (최대 레벨 다음을 물어볼 때도 쓰므로 경고를 찍지 않는다)
	const FLB_DT_LevelExp*			FindLevelExpRow(int32 Level) const;
	
	static ULB_GISubsystem_Data* Get_Subsystem_Data(const UObject* WorldContext);
	
	UFUNCTION(BlueprintPure, Category = "LB|Data")
	ULB_DA_ItemInfo* GetItemInfo(FName ItemCode) const;

	UFUNCTION(BlueprintPure, Category = "LB|Data")
	ULB_DA_SkillInfo* GetSkillInfo(FName SkillCode) const;
private:
	UPROPERTY()
	TObjectPtr<UDataTable> MasterItemTable;

	UPROPERTY()
	TObjectPtr<UDataTable> WeaponInfoTable;

	UPROPERTY()
	TObjectPtr<UDataTable> MasterSkillTable;

	UPROPERTY()
	TObjectPtr<UDataTable> LevelExpTable;
};
