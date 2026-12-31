// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DataAsset.h"
#include "LB_MonsterDataAsset.generated.h"

class UGameplayAbility;
class UGameplayEffect;
class ULB_LootTableDataAsset;
class ALB_DropItem;

/**
 * 몬스터 초기 GAS 설정. 런타임 상태는 기록하지 않는다.
 */
UCLASS()
class LB_API ULB_MonsterDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
#pragma region AttributeSet
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats|Name")
	FName Monster_Name = TEXT("Default_Monster");
	
	//  체력 관련
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats|Speed")
	float Speed = 700.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats|Health")
	float Health = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats|Health")
	float MaxHealth = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats|Combat")
	float Attack = 10.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats|Combat")
	float Armor = 5.f;

	// 처치 경험치 (고정값). 파티원이 몇 명이든 각자 이 값을 그대로 받는다. 0이면 지급하지 않음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats|Reward", meta = (ClampMin = "0"))
	float ExpReward = 10.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tags")
	FGameplayTag TeamTag;

#pragma  endregion

#pragma region DROPDATA
	// 선택 사항. 비어 있으면 처치 시 드롭을 생략한다 (사망 처리에는 영향 없음)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Drop")
	TObjectPtr<ULB_LootTableDataAsset> LootTable;

	// 선택 사항. 비어 있으면 처치 시 드롭을 생략한다
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Drop")
	TSubclassOf<ALB_DropItem> DropItemClass;
#pragma endregion
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS")
	TArray<TSubclassOf<UGameplayAbility>> StartupGA;

	// 기본 Attribute, Team.Monster 태그 등을 부여하는 GE
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS")
	TArray<TSubclassOf<UGameplayEffect>> StartupGE;
};
