// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DataAsset.h"
#include "LB_DA_ClassInfo.generated.h"

class ALB_AppearancePreviewActor;
class ULB_PlayerDataAsset;
class UPaperSprite;

/** 유형 선택 화면 오른쪽 특징 막대 한 줄 (예: 공격 4 / 사거리 2) */
USTRUCT(BlueprintType)
struct FLB_ClassStat
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Class")
	FText Label;

	/** 1 ~ MaxValue 칸 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Class", meta = (ClampMin = "0", ClampMax = "5"))
	int32 Value = 3;
};

/**
 * 캐릭터 유형 하나의 정보 (DA_Class_Rogue 등).
 * - 표시용: 이름 / 설명 / 아이콘 / 모션 영상 / 특징 막대
 * - 게임용: 이 유형의 기본 시작값 ULB_PlayerDataAsset (DA_PlayerData_00 등)
 */
UCLASS(BlueprintType)
class LB_API ULB_DA_ClassInfo : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Class.Rogue / Class.Archer / Class.Katana / Class.Mage */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Class", meta = (Categories = "Class"))
	FGameplayTag ClassTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Class")
	FText DisplayName;

	/** 왼쪽 목록 이름 아래 보조 설명 (예: 근접 · 연타) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Class")
	FText ListSubText;

	/** 무기 한 줄 소개 (예: 쌍단검) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Class")
	FText WeaponText;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Class", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Class")
	TSoftObjectPtr<UPaperSprite> Icon;

	/**
	 * 오른쪽 모션 영상 (MediaSource 에셋, 예: FileMediaSource).
	 * C++은 Media 모듈에 의존하지 않도록 UObject로 들고, 재생은 WBP에서 한다.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Class", meta = (AllowedClasses = "/Script/MediaAssets.MediaSource"))
	TSoftObjectPtr<UObject> PreviewMedia;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Class")
	TArray<FLB_ClassStat> Stats;

	/** 외형 페이지에 세울 프리뷰 (BP_AppearancePreview_Rogue 등). 메시와 외형 선택지는 이 BP가 갖고 있다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Class")
	TSoftClassPtr<ALB_AppearancePreviewActor> PreviewActorClass;

	/** false면 목록에는 보이지만 "준비 중"으로 선택 불가 (아직 안 만든 유형) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Class")
	bool bPlayable = true;

	/** 이 유형의 기본 시작값 (GA/GE/스탯/시작 아이템/스킬 목록) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Class")
	TSoftObjectPtr<ULB_PlayerDataAsset> PlayerData;
};

/**
 * 유형 목록 (DA_ClassRegistry 하나만 만든다).
 * 유형 선택 화면과 PlayerState가 같은 에셋을 보고,
 * 유형 태그 → ClassInfo → PlayerDataAsset 순으로 찾는다.
 */
UCLASS(BlueprintType)
class LB_API ULB_DA_ClassRegistry : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** 목록 화면에 이 순서대로 나온다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Class")
	TArray<TObjectPtr<ULB_DA_ClassInfo>> Classes;

	/** 유형을 못 찾았을 때 쓸 유형 (Class.Rogue) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Class", meta = (Categories = "Class"))
	FGameplayTag DefaultClassTag;

	/** 정확히 같은 태그의 ClassInfo. 없으면 nullptr */
	UFUNCTION(BlueprintPure, Category = "LB|Class")
	ULB_DA_ClassInfo* FindClass(FGameplayTag ClassTag) const;

	/** 태그로 찾고, 없으면 DefaultClassTag, 그것도 없으면 첫 번째 */
	UFUNCTION(BlueprintPure, Category = "LB|Class")
	ULB_DA_ClassInfo* FindClassOrDefault(FGameplayTag ClassTag) const;
};
