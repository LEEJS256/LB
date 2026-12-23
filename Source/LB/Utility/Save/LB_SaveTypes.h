// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "LB_SaveTypes.generated.h"

/**
 * 캐릭터 외형.
 * 지금은 프리셋 ID만 쓰고, 메타휴먼이 붙으면 여기에 필드를 추가한다.
 * (새 필드는 항상 기본값을 가져서 옛 세이브를 읽어도 깨지지 않게)
 */
USTRUCT(BlueprintType)
struct FLB_AppearanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Save")
	FName PresetId = TEXT("Default");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Save")
	int32 AppearanceVersion = 1;
};

/** 목록 세이브에 들어가는 슬롯 요약 (이어하기 목록·이름 중복 확인용) */
USTRUCT(BlueprintType)
struct FLB_CharacterSummary
{
	GENERATED_BODY()

	/** false면 빈 슬롯 */
	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	bool bUsed = false;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	FString CharacterName;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	FGameplayTag ClassTag;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	int32 Level = 1;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	FDateTime LastPlayed;
};

/**
 * 캐릭터 한 명의 저장 데이터.
 * 1차 범위: 이름 / 유형 / 외형 / 레벨 / 시간.
 * 다음 범위(인벤토리·장비·스킬·퀵슬롯·골드·위치)는 SaveVersion을 올리면서 추가한다.
 */
USTRUCT(BlueprintType)
struct FLB_CharacterSaveData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	FString CharacterName;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	FGameplayTag ClassTag;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	FLB_AppearanceData Appearance;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	int32 Level = 1;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	FDateTime CreatedAt;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	FDateTime LastPlayed;

	bool IsValid() const { return !CharacterName.IsEmpty() && ClassTag.IsValid(); }
};

/** 캐릭터 생성 결과 (UI 안내 문구 분기용) */
UENUM(BlueprintType)
enum class ELB_CreateCharacterResult : uint8
{
	Success,
	InvalidName,	// 형식 규칙 위반 (2~12자, 한글/영문/숫자)
	NameTaken,		// 내 세이브에 같은 이름이 있음
	NoEmptySlot,	// 슬롯 4개가 다 참
	InvalidClass,	// 유형 태그가 비었거나 Class.* 가 아님
	SaveFailed		// 파일 쓰기 실패
};
