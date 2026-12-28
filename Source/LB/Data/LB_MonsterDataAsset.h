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
 * 몬스터 평상시 배회와 전투 인식 설정. 반경 0은 해당 동작 비활성, 시간 0은 즉시 처리.
 * 런타임에서는 ALB_MonsterBase::GetAwarenessSettings()로 정규화된 사본을 읽는다.
 */
USTRUCT(BlueprintType)
struct FLB_MonsterAwarenessSettings
{
	GENERATED_BODY()

	// 플레이어 거리 인식 반경(cm)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Awareness", meta = (ClampMin = "0.0", UIMin = "0.0", Units = "cm"))
	float SightRadius = 600.f;

	// 주변 아군에게 발견을 전파하는 반경(cm)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Awareness", meta = (ClampMin = "0.0", UIMin = "0.0", Units = "cm"))
	float AllyRadius = 500.f;

	// 평상시 배회 반경(cm)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Awareness", meta = (ClampMin = "0.0", UIMin = "0.0", Units = "cm"))
	float WanderRadius = 200.f;

	// 직접 발견(거리·피격) 후 반응 지연 구간(초, Min~Max)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Awareness")
	FVector2D DirectDelay = FVector2D(0.3f, 0.8f);

	// 전파받은 발견 후 반응 지연 구간(초, Min~Max)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Awareness")
	FVector2D RelayDelay = FVector2D(0.5f, 1.2f);

	// 평상시 대기 시간 구간(초, Min~Max)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Awareness")
	FVector2D IdleDuration = FVector2D(2.f, 5.f);
};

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

	// 평상시 대기·배회와 인식 설정. 기존 DA는 구조체 기본값을 사용한다
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Awareness")
	FLB_MonsterAwarenessSettings Awareness;
};
