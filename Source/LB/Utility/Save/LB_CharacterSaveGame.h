// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "LB_SaveTypes.h"
#include "LB_CharacterSaveGame.generated.h"

/**
 * 캐릭터 슬롯 세이브 (캐릭터 1명당 파일 1개: LB_Char_0 ~ LB_Char_3).
 * 직접 만들거나 읽지 말고 ULB_SaveSubsystem을 거친다.
 */
UCLASS()
class LB_API ULB_CharacterSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** 이 파일이 저장될 때의 구조 버전. 구조가 바뀌면 ULB_SaveSubsystem::CurrentSaveVersion을 올린다 */
	UPROPERTY()
	int32 SaveVersion = 0;

	UPROPERTY()
	FLB_CharacterSaveData Data;
};
