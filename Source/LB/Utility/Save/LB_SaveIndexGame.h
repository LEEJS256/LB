// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "LB_SaveTypes.h"
#include "LB_SaveIndexGame.generated.h"

/**
 * 목록 세이브 (파일 1개: LB_Index).
 * 슬롯 요약만 담아서 이어하기 목록과 이름 중복 확인은 이것만 읽는다.
 */
UCLASS()
class LB_API ULB_SaveIndexGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 SaveVersion = 0;

	/** 슬롯 번호 = 배열 인덱스. 항상 ULB_SaveSubsystem::MaxSlots 크기 */
	UPROPERTY()
	TArray<FLB_CharacterSummary> Slots;
};
