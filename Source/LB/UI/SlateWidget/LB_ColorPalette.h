// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Fonts/SlateFontInfo.h"
#include "UI/UI_Utility/FLB_SquareBoxStyle.h"
#include "LB_ColorPalette.generated.h"

class SLB_Button;
class SLB_ColorPalette;
class SMenuAnchor;
struct FLB_ColorPaletteLook;

DECLARE_DELEGATE_OneParam(FLB_OnPaletteColorChanged, FLinearColor /*Color*/);

/**
 * UMG용 색 고르기 버튼. 디자이너 팔레트의 LB 분류에 나온다.
 * - 평소에는 [색 견본 + 글자] 버튼만 보이고, 누르면 버튼 아래에 작은 팝업으로 팔레트가 뜬다
 * - 팝업 밖을 누르거나 버튼을 다시 누르면 닫힌다
 * - bOpenAsPopup을 끄면 버튼 없이 팔레트를 그 자리에 바로 그린다
 */
UCLASS()
class LB_API ULB_ColorPalette : public UWidget
{
	GENERATED_BODY()

public:
	ULB_ColorPalette();

	/** 사용자가 색을 고를 때 (드래그 중에도 계속). SetColor로는 안 부른다 */
	FLB_OnPaletteColorChanged OnColorChanged;

	void SetColor(const FLinearColor& InColor);

	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	// ---- 버튼 ----
	/** 바꾸면 위젯을 다시 Compile 해야 반영된다 */
	UPROPERTY(EditAnywhere, Category = "LB|Button")
	bool bOpenAsPopup = true;

	UPROPERTY(EditAnywhere, Category = "LB|Button", meta = (EditCondition = "bOpenAsPopup"))
	FText ButtonText;

	UPROPERTY(EditAnywhere, Category = "LB|Button", meta = (EditCondition = "bOpenAsPopup"))
	FSlateFontInfo ButtonFont;

	/** 버튼 크기는 Box Size */
	UPROPERTY(EditAnywhere, Category = "LB|Button", meta = (EditCondition = "bOpenAsPopup"))
	FLB_SquareBoxStyle ButtonStyle;

	// ---- 팔레트 ----
	/** 색 예시 칸. 끝에 직접 고르기(무지개) 칸이 자동으로 붙는다 */
	UPROPERTY(EditAnywhere, Category = "LB|Palette")
	TArray<FColor> Presets;

	/** 한 줄에 놓는 칸 수 */
	UPROPERTY(EditAnywhere, Category = "LB|Palette", meta = (ClampMin = "1"))
	int32 Columns = 6;

	/** 색 예시 칸 한 변 */
	UPROPERTY(EditAnywhere, Category = "LB|Palette", meta = (ClampMin = "8"))
	float CellSize = 30.f;

	/** 펼쳤을 때 색 상자 한 변 */
	UPROPERTY(EditAnywhere, Category = "LB|Palette", meta = (ClampMin = "60"))
	float PickerSize = 180.f;

	/** 색 코드(#RRGGBB) 글꼴 */
	UPROPERTY(EditAnywhere, Category = "LB|Palette")
	FSlateFontInfo Font;

	/** 켜면 무지개 칸을 누르지 않아도 색 상자까지 펼쳐서 연다 */
	UPROPERTY(EditAnywhere, Category = "LB|Palette")
	bool bStartExpanded = false;

private:
	TSharedRef<SWidget> MakePopupButton();
	TSharedRef<SLB_ColorPalette> MakePalette();
	FLB_ColorPaletteLook MakeLook() const;

	TSharedRef<SWidget> HandleGetPopupContent();
	void HandlePopupOpenChanged(bool bOpen);
	FReply HandleButtonClicked();
	void HandleColorPicked(FLinearColor InColor);

	/** 지금 고른 색 */
	FLinearColor Color = FLinearColor(0.1f, 0.05f, 0.03f);

	/** 팝업이 마지막으로 닫힌 시각. 버튼을 눌러 닫혔는데 손을 뗄 때 다시 열리는 것을 막는다 */
	double PopupClosedTime = 0.0;

	TSharedPtr<SLB_ColorPalette> MyPalette;
	TSharedPtr<SLB_Button> MyButton;
	TSharedPtr<SMenuAnchor> MyAnchor;
};

/**
 * 피부색용 팔레트. 기능은 ULB_ColorPalette와 같고 버튼 글자와 색 예시만 피부색으로 바꾼 것.
 * 색은 피부 텍스처에 곱해지므로 첫 칸(흰색)이 원래 피부색이다.
 */
UCLASS()
class LB_API ULB_SkinPalette : public ULB_ColorPalette
{
	GENERATED_BODY()

public:
	ULB_SkinPalette();
};
