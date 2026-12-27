// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UI/UI_Utility/LB_EquipSlotKey.h"
#include "Utility/LB_SkillEntry.h"
#include "LB_SaveTypes.generated.h"

/** 얼굴 슬라이더 값 하나 (-1 ~ 1, 0 = 원래 얼굴) */
USTRUCT(BlueprintType)
struct FLB_FaceSliderValue
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Save")
	FName SliderId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Save")
	float Value = 0.f;
};

/**
 * 캐릭터 외형. 세이브와 네트워크 복제에 같이 쓰므로 에셋 대신 ID와 수치만 담는다.
 * 선택지와 범위는 ULB_DA_AppearanceOptions, 적용은 ULB_AppearanceComponent.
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

	/** 비어 있으면 선택지 에셋의 기본 헤어 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Save")
	FName HairId;

	/** false면 헤어 에셋의 원래 색 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Save")
	bool bUseHairColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Save")
	FLinearColor HairColor = FLinearColor(0.1f, 0.05f, 0.03f);

	/** false면 피부 텍스처의 원래 색 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Save")
	bool bUseSkinColor = false;

	/** 피부 텍스처에 곱하는 색. 흰색 = 원래 피부 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Save")
	FLinearColor SkinColor = FLinearColor::White;

	// 아래 배율은 전부 1 = 원래 모습
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Save")
	float HairLength = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Save")
	float HeightScale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Save")
	float ArmThickness = 1.f;

	/** 0이 아닌 슬라이더만 들어 있다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Save")
	TArray<FLB_FaceSliderValue> FaceSliders;

	float GetFaceSlider(FName SliderId) const
	{
		const FLB_FaceSliderValue* Found = FaceSliders.FindByPredicate([SliderId](const FLB_FaceSliderValue& Entry)
		{
			return Entry.SliderId == SliderId;
		});
		return Found ? Found->Value : 0.f;
	}

	void SetFaceSlider(FName SliderId, float Value)
	{
		FLB_FaceSliderValue* Found = FaceSliders.FindByPredicate([SliderId](const FLB_FaceSliderValue& Entry)
		{
			return Entry.SliderId == SliderId;
		});
		if (!Found)
		{
			Found = &FaceSliders.AddDefaulted_GetRef();
			Found->SliderId = SliderId;
		}
		Found->Value = Value;
	}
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

/** 인벤토리 한 칸 (빈 칸은 저장하지 않는다) */
USTRUCT(BlueprintType)
struct FLB_SavedItem
{
	GENERATED_BODY()

	/** 인벤토리 칸 번호. 배치를 그대로 되돌리는 데 쓴다 */
	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	int32 SlotIndex = 0;

	/** 마스터 아이템 DT의 RowName */
	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	FName ItemCode;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	int32 Count = 1;
};

/** 장비창 한 칸 */
USTRUCT(BlueprintType)
struct FLB_SavedEquip
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	FLB_EquipSlotKey SlotKey;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	FName ItemCode;
};

/** 인벤토리 + 장비. ULB_InventoryComponent의 ExportSaveData / ImportSaveData가 채우고 되돌린다 */
USTRUCT(BlueprintType)
struct FLB_InventorySaveData
{
	GENERATED_BODY()

	/** 해금된 인벤토리 칸 수 */
	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	int32 UnlockedSlots = 0;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	TArray<FLB_SavedItem> Items;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	TArray<FLB_SavedEquip> Equipped;
};

/** 플레이하면서 바뀌는 값 묶음 */
USTRUCT(BlueprintType)
struct FLB_CharacterProgress
{
	GENERATED_BODY()

	/** false면 아직 한 번도 저장하지 않은 캐릭터(새 캐릭터, 옛 세이브) → DA 기본값과 시작 아이템을 쓴다 */
	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	bool bSaved = false;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	float Exp = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	float MaxExp = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	float Gold = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	FLB_InventorySaveData Inventory;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	TArray<FLB_SkillEntry> Skills;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	int32 SkillPoints = 0;

	/** 퀵슬롯 배치. 배열 순서 = 칸 번호, None = 빈 칸 */
	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	TArray<FName> QuickSkills;

	UPROPERTY(BlueprintReadOnly, Category = "LB|Save")
	TArray<FName> QuickItems;
};

/**
 * 캐릭터 한 명의 저장 데이터.
 * 버전 1: 이름 / 유형 / 외형 / 레벨 / 시간.
 * 버전 2: Progress(경험치·골드·인벤토리·장비·스킬·퀵슬롯) 추가.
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
	FLB_CharacterProgress Progress;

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
