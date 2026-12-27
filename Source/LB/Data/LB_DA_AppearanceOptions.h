// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Utility/Save/LB_SaveTypes.h"
#include "LB_DA_AppearanceOptions.generated.h"

class UAnimInstance;
class USkeletalMesh;

/** 헤어 본에서 "길이" 방향인 축. 길이 대신 두께가 변하면 다른 축으로 바꾼다 */
UENUM(BlueprintType)
enum class ELB_HairLengthAxis : uint8
{
	X,
	Y,
	Z,
	Uniform		// 길이와 두께가 같이 변함
};

/** 고를 수 있는 헤어 하나 */
USTRUCT(BlueprintType)
struct FLB_HairOption
{
	GENERATED_BODY()

	/** 세이브에 저장되는 값. 한번 정하면 바꾸지 않는다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Appearance")
	FName HairId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Appearance")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Appearance")
	TSoftObjectPtr<USkeletalMesh> Mesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Appearance")
	ELB_HairLengthAxis LengthAxis = ELB_HairLengthAxis::X;
};

/** 머리색을 넣을 머티리얼 파라미터 하나 (뿌리는 어둡게, 끝은 밝게) */
USTRUCT(BlueprintType)
struct FLB_HairColorParam
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Appearance")
	FName ParamName;

	/** 고른 색에 곱하는 밝기 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Appearance", meta = (ClampMin = "0"))
	float Brightness = 1.f;
};

/** 외형 화면에서 슬라이더를 묶는 분류 */
UENUM(BlueprintType)
enum class ELB_SliderCategory : uint8
{
	Face,
	Body
};

/** 슬라이더가 움직이는 모프 하나 */
USTRUCT(BlueprintType)
struct FLB_MorphWeight
{
	GENERATED_BODY()

	/** 메시의 모프 타깃 이름 (예: browOuterUpLeft) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Appearance")
	FName MorphName;

	/** 슬라이더를 끝까지 밀었을 때의 모프 값. 과하면 줄이고, 음수면 모프가 반대로 움직인다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Appearance")
	float MaxWeight = 1.f;
};

/**
 * 모프 슬라이더 하나. 좌우로 나뉜 모프는 한 목록에 같이 넣어 동시에 움직인다.
 * 범위는 -1 ~ 1이고, NegativeMorphs가 비어 있으면 0 ~ 1.
 */
USTRUCT(BlueprintType)
struct FLB_FaceSliderOption
{
	GENERATED_BODY()

	/** 세이브에 저장되는 값 (예: BrowHeight) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Appearance")
	FName SliderId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Appearance")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Appearance")
	ELB_SliderCategory SliderCategory = ELB_SliderCategory::Face;

	/** 값이 +일 때 움직이는 모프 (예: 눈썹 올리기) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Appearance")
	TArray<FLB_MorphWeight> PositiveMorphs;

	/** 값이 -일 때 움직이는 모프 (예: 눈썹 내리기). 비우면 슬라이더 최소값이 0 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Appearance")
	TArray<FLB_MorphWeight> NegativeMorphs;

	float GetMinValue() const { return NegativeMorphs.IsEmpty() ? 0.f : -1.f; }
};

/**
 * 기본 캐릭터 메시 하나에 대한 외형 선택지 (DA_Appearance_Rogue 등).
 * 직업별 메시가 생기면 메시마다 하나씩 만든다.
 */
UCLASS(BlueprintType)
class LB_API ULB_DA_AppearanceOptions : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	ULB_DA_AppearanceOptions();

	// ---- 헤어 ----
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Hair")
	TArray<FLB_HairOption> Hairs;

	/** 세이브에 헤어가 없을 때 쓰는 헤어. 비우면 몸 메시에 붙어 있는 원래 머리를 그대로 쓴다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Hair")
	FName DefaultHairId;

	/** 몸 메시에 합쳐진 원래 머리의 머티리얼 슬롯. 다른 헤어를 끼울 때 숨긴다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Hair")
	TArray<FName> BodyHairSlots;

	/** 헤어용 ABP (부모 클래스 ULB_AppearanceAnimInstance). 비우면 몸 포즈만 따라가고 길이 조절은 안 됨 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Hair")
	TSubclassOf<UAnimInstance> HairAnimClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Hair")
	TArray<FLB_HairColorParam> HairColorParams;

	// ---- 피부 ----
	/** 피부색을 넣을 몸 메시의 머티리얼 슬롯. 얼굴과 몸을 같이 넣어야 목에서 색이 끊기지 않는다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Skin")
	TArray<FName> SkinSlots;

	/** 피부 텍스처에 곱해지는 색 파라미터. 머티리얼에서 Use MatID Color 1이 켜져 있어야 한다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Skin")
	FName SkinColorParam;

	// ---- 조절 범위 (X = 최소, Y = 최대) ----
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Range")
	FVector2D HairLengthRange = FVector2D(0.6f, 1.4f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Range")
	FVector2D HeightRange = FVector2D(0.9f, 1.1f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Range")
	FVector2D ArmThicknessRange = FVector2D(0.85f, 1.25f);

	// ---- 모프 슬라이더 (얼굴 / 체형). 기본값은 생성자에서 채운다 ----
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Face", meta = (TitleProperty = "SliderId"))
	TArray<FLB_FaceSliderOption> FaceSliders;

	const FLB_HairOption* FindHair(FName HairId) const;

	/** 없는 헤어는 기본 헤어로, 수치는 범위 안으로 맞춘 사본 */
	UFUNCTION(BlueprintPure, Category = "LB|Appearance")
	FLB_AppearanceData MakeValid(const FLB_AppearanceData& In) const;
};
