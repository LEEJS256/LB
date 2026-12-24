// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Utility/Save/LB_SaveTypes.h"
#include "LB_AppearancePageWidget.generated.h"

class ALB_AppearancePreviewActor;
class UImage;
class UMaterialInterface;
class UPanelWidget;
class UTextBlock;
class ULB_AppearanceSliderRow;
class ULB_Button;
class ULB_ColorPalette;
class ULB_DA_AppearanceOptions;
class ULB_DA_ClassInfo;
enum class ELB_PreviewView : uint8;
struct FGameplayTag;

/** 모프가 아닌 슬라이더 종류 */
enum class ELB_ShapeSlider : uint8
{
	HairLength,
	Height
};

/**
 * 캐릭터 생성 ② 외형 페이지 (WBP_AppearancePage). WBP_CharacterCreate의 외형 페이지 안에 넣는다.
 * - 유형의 PreviewActorClass를 스폰해 Img_Preview에 보여준다. 드래그 = 회전, 휠 = 확대
 * - 슬라이더 줄은 외형 선택지 DA(ULB_DA_AppearanceOptions)를 읽어 자동으로 만든다.
 *   DA에 슬라이더를 추가하면 여기에도 바로 나온다.
 * - 다음/이전 버튼과 저장은 ULB_CharacterCreateWidget이 맡는다.
 */
UCLASS(Abstract)
class LB_API ULB_AppearancePageWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void OpenPage(const ULB_DA_ClassInfo* ClassInfo, const FLB_AppearanceData& InAppearance);

	/** 프리뷰 촬영만 멈춘다. 액터는 위젯이 사라질 때 지운다 */
	void ClosePage();

	bool IsOpen() const { return bOpen; }

	const FLB_AppearanceData& GetAppearance() const { return Appearance; }

	/** 지금 고른 헤어 이름 (이름 페이지 요약용) */
	FText GetHairDisplayName() const;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent) override;

	// ---- 설정 (WBP Class Defaults) ----
	/** WBP_AppearanceSliderRow */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Appearance")
	TSubclassOf<ULB_AppearanceSliderRow> SliderRowClass;

	/** 렌더 타깃을 그릴 UI 머티리얼 (M_UI_AppearancePreview, 텍스처 파라미터 PreviewTexture) */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Appearance")
	TObjectPtr<UMaterialInterface> PreviewMaterial;

	/** 프리뷰 액터를 스폰할 곳. 맵과 겹치지 않는 먼 곳 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Appearance")
	FVector PreviewLocation = FVector(0.f, 0.f, -20000.f);

	/** 마우스 1픽셀당 회전 각도 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Appearance")
	float RotateSpeed = 0.5f;

	/** 휠 한 칸당 확대량 (0 ~ 1 중) */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Appearance")
	float ZoomStep = 0.2f;

	// ---- 프리뷰 ----
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Img_Preview;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<ULB_Button> Btn_ViewFace;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<ULB_Button> Btn_ViewBody;

	/** 외형 전부 처음 상태로 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<ULB_Button> Btn_ResetAll;

	// ---- 헤어 ----
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_Button> Btn_HairPrev;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_Button> Btn_HairNext;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_HairName;

	/** 누르면 HairPalette가 펼쳐지고, 다시 누르면 접힌다. 없으면 팔레트가 항상 보인다 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<ULB_Button> Btn_HairColor;

	/** 머리색 팔레트 (디자이너 팔레트의 LB > LB Color Palette) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<ULB_ColorPalette> HairPalette;

	/** 고른 머리색 견본. 원래 색이면 숨긴다 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_HairColor;

	/** 머리색을 헤어 원래 색으로 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<ULB_Button> Btn_HairColorReset;

	// ---- 피부 ----
	/** 피부색 팔레트 (디자이너 팔레트의 LB > LB Skin Palette) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<ULB_ColorPalette> SkinPalette;

	/** 피부색을 원래 색으로 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<ULB_Button> Btn_SkinColorReset;

	// ---- 슬라이더가 쌓일 곳 (VerticalBox) ----
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> HairSliderList;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> FaceSliderList;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> BodySliderList;

private:
	UFUNCTION()
	void HandleViewFaceClicked();

	UFUNCTION()
	void HandleViewBodyClicked();

	UFUNCTION()
	void HandleResetAllClicked();

	UFUNCTION()
	void HandleHairPrevClicked();

	UFUNCTION()
	void HandleHairNextClicked();

	UFUNCTION()
	void HandleHairColorClicked();

	UFUNCTION()
	void HandleHairColorResetClicked();

	UFUNCTION()
	void HandleSkinColorResetClicked();

	void HandleHairColorPicked(FLinearColor Color);
	void HandleSkinColorPicked(FLinearColor Color);

	void HandleShapeChanged(float Value, ELB_ShapeSlider Slider);
	void HandleMorphChanged(float Value, FName SliderId);

	void SpawnPreview(const ULB_DA_ClassInfo* ClassInfo);
	void DestroyPreview();
	const ULB_DA_AppearanceOptions* GetOptions() const;

	void BuildRows();
	ULB_AppearanceSliderRow* AddRow(UPanelWidget* Panel, const FText& Label, float Min, float Max);
	void AddShapeRow(UPanelWidget* Panel, ELB_ShapeSlider Slider, const FText& Label, float Min, float Max);

	/** 현재 외형 값을 슬라이더와 글자에 반영 */
	void RefreshControls();
	void RefreshHairControls();
	void RefreshSkinControls();
	float GetShapeValue(ELB_ShapeSlider Slider) const;

	void ApplyToPreview();
	void ChangeHair(int32 Direction);
	void SetPaletteOpen(bool bOpenPalette);
	void FocusView(ELB_PreviewView NewView);

	void PlayUISound(const FGameplayTag& SoundTag) const;

	UPROPERTY(Transient)
	TObjectPtr<ALB_AppearancePreviewActor> Preview;

	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<ULB_AppearanceSliderRow>> MorphRows;

	/** 키 = ELB_ShapeSlider */
	UPROPERTY(Transient)
	TMap<uint8, TObjectPtr<ULB_AppearanceSliderRow>> ShapeRows;

	/** 고를 수 있는 헤어. 원래 머리를 쓰는 유형이면 첫 칸이 None */
	TArray<FName> HairIds;

	FLB_AppearanceData Appearance;

	/** 마지막으로 맞춘 시점. 헤어/체형을 계속 만질 때 직접 조절한 확대를 되돌리지 않게 */
	TOptional<ELB_PreviewView> FocusedView;

	bool bOpen = false;
	bool bDragging = false;
};
