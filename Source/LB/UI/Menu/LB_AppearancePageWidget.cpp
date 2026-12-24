// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Menu/LB_AppearancePageWidget.h"

#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Data/LB_DA_AppearanceOptions.h"
#include "Data/LB_DA_ClassInfo.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameplayTagContainer.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Character/LB_AppearancePreviewActor.h"
#include "Subsystem/LB_SoundSubsystem.h"
#include "UI/Menu/LB_AppearanceSliderRow.h"
#include "UI/SlateWidget/LB_Button.h"
#include "UI/SlateWidget/LB_ColorPalette.h"
#include "Utility/LB_NativeGameplayTag.h"

#define LOCTEXT_NAMESPACE "LB_AppearancePage"

void ULB_AppearancePageWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_ViewFace)
		Btn_ViewFace->OnClicked.AddUniqueDynamic(this, &ULB_AppearancePageWidget::HandleViewFaceClicked);

	if (Btn_ViewBody)
		Btn_ViewBody->OnClicked.AddUniqueDynamic(this, &ULB_AppearancePageWidget::HandleViewBodyClicked);

	if (Btn_ResetAll)
		Btn_ResetAll->OnClicked.AddUniqueDynamic(this, &ULB_AppearancePageWidget::HandleResetAllClicked);

	if (Btn_HairPrev)
		Btn_HairPrev->OnClicked.AddUniqueDynamic(this, &ULB_AppearancePageWidget::HandleHairPrevClicked);

	if (Btn_HairNext)
		Btn_HairNext->OnClicked.AddUniqueDynamic(this, &ULB_AppearancePageWidget::HandleHairNextClicked);

	if (Btn_HairColor)
		Btn_HairColor->OnClicked.AddUniqueDynamic(this, &ULB_AppearancePageWidget::HandleHairColorClicked);

	if (HairPalette)
		HairPalette->OnColorChanged.BindUObject(this, &ULB_AppearancePageWidget::HandleHairColorPicked);
	else
		UE_LOG(LogTemp, Warning, TEXT("[AppearancePage] HairPalette가 없음 - WBP_AppearancePage에 LB Color Palette 추가"));

	if (Btn_HairColorReset)
		Btn_HairColorReset->OnClicked.AddUniqueDynamic(this, &ULB_AppearancePageWidget::HandleHairColorResetClicked);

	if (SkinPalette)
		SkinPalette->OnColorChanged.BindUObject(this, &ULB_AppearancePageWidget::HandleSkinColorPicked);

	if (Btn_SkinColorReset)
		Btn_SkinColorReset->OnClicked.AddUniqueDynamic(this, &ULB_AppearancePageWidget::HandleSkinColorResetClicked);
}

void ULB_AppearancePageWidget::NativeDestruct()
{
	for (ULB_Button* Button : { Btn_ViewFace.Get(), Btn_ViewBody.Get(), Btn_ResetAll.Get(),
		Btn_HairPrev.Get(), Btn_HairNext.Get(), Btn_HairColor.Get(), Btn_HairColorReset.Get(),
		Btn_SkinColorReset.Get() })
	{
		if (Button)
			Button->OnClicked.RemoveAll(this);
	}

	if (HairPalette)
		HairPalette->OnColorChanged.Unbind();

	if (SkinPalette)
		SkinPalette->OnColorChanged.Unbind();

	ClosePage();
	DestroyPreview();

	Super::NativeDestruct();
}

// =====================================================================
// 열기 / 닫기
// =====================================================================

void ULB_AppearancePageWidget::OpenPage(const ULB_DA_ClassInfo* ClassInfo, const FLB_AppearanceData& InAppearance)
{
	bOpen = true;
	Appearance = InAppearance;

	SpawnPreview(ClassInfo);
	ApplyToPreview();

	BuildRows();
	RefreshControls();
	SetPaletteOpen(false);

	FocusedView.Reset();
	if (Preview)
	{
		Preview->ResetYaw();
		Preview->SetView(ELB_PreviewView::Body);
		Preview->SetPreviewActive(true);
	}
}

void ULB_AppearancePageWidget::ClosePage()
{
	bOpen = false;
	bDragging = false;

	if (IsValid(Preview))
		Preview->SetPreviewActive(false);
}

void ULB_AppearancePageWidget::SpawnPreview(const ULB_DA_ClassInfo* ClassInfo)
{
	UClass* PreviewClass = ClassInfo ? ClassInfo->PreviewActorClass.LoadSynchronous() : nullptr;

	// 같은 유형이면 이미 만든 액터를 다시 쓴다
	if (IsValid(Preview) && Preview->GetClass() == PreviewClass)
		return;

	DestroyPreview();

	UWorld* World = GetWorld();
	if (!PreviewClass || !World)
	{
		UE_LOG(LogTemp, Warning, TEXT("[AppearancePage] PreviewActorClass가 비어 있음 - DA_Class_* 확인"));
		if (Img_Preview)
			Img_Preview->SetVisibility(ESlateVisibility::Hidden);

		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.ObjectFlags |= RF_Transient;
	Preview = World->SpawnActor<ALB_AppearancePreviewActor>(PreviewClass, PreviewLocation, FRotator::ZeroRotator, Params);
	if (!Preview || !Img_Preview)
		return;

	Img_Preview->SetVisibility(ESlateVisibility::Visible);

	if (!PreviewMaterial)
	{
		UE_LOG(LogTemp, Warning, TEXT("[AppearancePage] PreviewMaterial이 비어 있음 - 프리뷰가 투명하게 보일 수 있음"));
		Img_Preview->SetBrushResourceObject(Preview->GetRenderTarget());
		return;
	}

	Img_Preview->SetBrushFromMaterial(PreviewMaterial);
	if (UMaterialInstanceDynamic* MID = Img_Preview->GetDynamicMaterial())
		MID->SetTextureParameterValue(TEXT("PreviewTexture"), Preview->GetRenderTarget());
}

void ULB_AppearancePageWidget::DestroyPreview()
{
	if (IsValid(Preview))
		Preview->Destroy();

	Preview = nullptr;
}

const ULB_DA_AppearanceOptions* ULB_AppearancePageWidget::GetOptions() const
{
	return IsValid(Preview) ? Preview->GetOptions() : nullptr;
}

void ULB_AppearancePageWidget::ApplyToPreview()
{
	if (!GetOptions())
		return;

	// 범위를 맞춘 값을 되받아서 화면과 세이브가 항상 같게 한다
	Preview->ApplyAppearance(Appearance);
	Appearance = Preview->GetAppearance();
}

// =====================================================================
// 슬라이더 만들기
// =====================================================================

void ULB_AppearancePageWidget::BuildRows()
{
	for (UPanelWidget* Panel : { HairSliderList.Get(), FaceSliderList.Get(), BodySliderList.Get() })
	{
		if (Panel)
			Panel->ClearChildren();
	}

	MorphRows.Reset();
	ShapeRows.Reset();
	HairIds.Reset();

	const ULB_DA_AppearanceOptions* Options = GetOptions();
	if (!Options)
		return;

	if (!SliderRowClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[AppearancePage] SliderRowClass가 비어 있음 - WBP_AppearanceSliderRow 지정"));
		return;
	}

	// 기본 헤어가 없으면 몸에 붙은 원래 머리도 선택지로 넣는다
	if (Options->DefaultHairId.IsNone())
		HairIds.Add(NAME_None);

	for (const FLB_HairOption& Hair : Options->Hairs)
	{
		if (!Hair.HairId.IsNone())
			HairIds.AddUnique(Hair.HairId);
	}

	AddShapeRow(HairSliderList, ELB_ShapeSlider::HairLength, LOCTEXT("HairLength", "머리 길이"),
		Options->HairLengthRange.X, Options->HairLengthRange.Y);

	AddShapeRow(BodySliderList, ELB_ShapeSlider::Height, LOCTEXT("Height", "키"),
		Options->HeightRange.X, Options->HeightRange.Y);

	for (const FLB_FaceSliderOption& Slider : Options->FaceSliders)
	{
		if (Slider.SliderId.IsNone() || MorphRows.Contains(Slider.SliderId))
			continue;

		UPanelWidget* Panel = Slider.SliderCategory == ELB_SliderCategory::Body ? BodySliderList : FaceSliderList;
		ULB_AppearanceSliderRow* Row = AddRow(Panel, Slider.DisplayName, Slider.GetMinValue(), 1.f);
		if (!Row)
			continue;

		Row->OnChanged.BindUObject(this, &ULB_AppearancePageWidget::HandleMorphChanged, Slider.SliderId);
		MorphRows.Add(Slider.SliderId, Row);
	}
}

ULB_AppearanceSliderRow* ULB_AppearancePageWidget::AddRow(UPanelWidget* Panel, const FText& Label, float Min, float Max)
{
	if (!Panel)
		return nullptr;

	ULB_AppearanceSliderRow* Row = CreateWidget<ULB_AppearanceSliderRow>(this, SliderRowClass);
	if (!Row)
		return nullptr;

	Row->Setup(Label, Min, Max);
	Panel->AddChild(Row);
	return Row;
}

void ULB_AppearancePageWidget::AddShapeRow(UPanelWidget* Panel, ELB_ShapeSlider Slider, const FText& Label, float Min, float Max)
{
	ULB_AppearanceSliderRow* Row = AddRow(Panel, Label, Min, Max);
	if (!Row)
		return;

	Row->OnChanged.BindUObject(this, &ULB_AppearancePageWidget::HandleShapeChanged, Slider);
	ShapeRows.Add(static_cast<uint8>(Slider), Row);
}

// =====================================================================
// 값 표시
// =====================================================================

void ULB_AppearancePageWidget::RefreshControls()
{
	for (const TPair<uint8, TObjectPtr<ULB_AppearanceSliderRow>>& Pair : ShapeRows)
		Pair.Value->SetValue(GetShapeValue(static_cast<ELB_ShapeSlider>(Pair.Key)));

	for (const TPair<FName, TObjectPtr<ULB_AppearanceSliderRow>>& Pair : MorphRows)
		Pair.Value->SetValue(Appearance.GetFaceSlider(Pair.Key));

	RefreshHairControls();
	RefreshSkinControls();
}

void ULB_AppearancePageWidget::RefreshHairControls()
{
	if (Txt_HairName)
		Txt_HairName->SetText(GetHairDisplayName());

	const bool bCanChange = HairIds.Num() > 1;
	if (Btn_HairPrev)
		Btn_HairPrev->SetIsEnabled(bCanChange);

	if (Btn_HairNext)
		Btn_HairNext->SetIsEnabled(bCanChange);

	if (HairPalette)
		HairPalette->SetColor(Appearance.HairColor);

	if (Img_HairColor)
	{
		Img_HairColor->SetColorAndOpacity(Appearance.HairColor);
		Img_HairColor->SetVisibility(Appearance.bUseHairColor ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}

	if (Btn_HairColorReset)
		Btn_HairColorReset->SetIsEnabled(Appearance.bUseHairColor);
}

void ULB_AppearancePageWidget::RefreshSkinControls()
{
	if (SkinPalette)
		SkinPalette->SetColor(Appearance.SkinColor);

	if (Btn_SkinColorReset)
		Btn_SkinColorReset->SetIsEnabled(Appearance.bUseSkinColor);
}

FText ULB_AppearancePageWidget::GetHairDisplayName() const
{
	const ULB_DA_AppearanceOptions* Options = GetOptions();
	const FLB_HairOption* Hair = Options ? Options->FindHair(Appearance.HairId) : nullptr;
	if (!Hair)
		return LOCTEXT("OriginalHair", "기본 머리");

	return Hair->DisplayName.IsEmpty() ? FText::FromName(Hair->HairId) : Hair->DisplayName;
}

float ULB_AppearancePageWidget::GetShapeValue(ELB_ShapeSlider Slider) const
{
	switch (Slider)
	{
	case ELB_ShapeSlider::HairLength:
		return Appearance.HairLength;
	case ELB_ShapeSlider::Height:
		return Appearance.HeightScale;
	}
	return 0.f;
}

// =====================================================================
// 조절
// =====================================================================

void ULB_AppearancePageWidget::HandleShapeChanged(float Value, ELB_ShapeSlider Slider)
{
	switch (Slider)
	{
	case ELB_ShapeSlider::HairLength:
		Appearance.HairLength = Value;
		FocusView(ELB_PreviewView::Hair);
		break;
	case ELB_ShapeSlider::Height:
		Appearance.HeightScale = Value;
		FocusView(ELB_PreviewView::Body);
		break;
	}

	ApplyToPreview();
}

void ULB_AppearancePageWidget::HandleMorphChanged(float Value, FName SliderId)
{
	Appearance.SetFaceSlider(SliderId, Value);

	const ULB_DA_AppearanceOptions* Options = GetOptions();
	const FLB_FaceSliderOption* Option = Options
		? Options->FaceSliders.FindByPredicate([SliderId](const FLB_FaceSliderOption& Slider) { return Slider.SliderId == SliderId; })
		: nullptr;
	if (Option)
		FocusView(Option->SliderCategory == ELB_SliderCategory::Body ? ELB_PreviewView::Body : ELB_PreviewView::Face);

	ApplyToPreview();
}

void ULB_AppearancePageWidget::ChangeHair(int32 Direction)
{
	if (HairIds.IsEmpty())
		return;

	const int32 Current = FMath::Max(HairIds.IndexOfByKey(Appearance.HairId), 0);
	Appearance.HairId = HairIds[(Current + Direction + HairIds.Num()) % HairIds.Num()];

	PlayUISound(TAG_Sound_UI_Click);
	FocusView(ELB_PreviewView::Hair);
	ApplyToPreview();
	RefreshHairControls();
}

void ULB_AppearancePageWidget::HandleHairPrevClicked()
{
	ChangeHair(-1);
}

void ULB_AppearancePageWidget::HandleHairNextClicked()
{
	ChangeHair(1);
}

void ULB_AppearancePageWidget::SetPaletteOpen(bool bOpenPalette)
{
	if (!HairPalette)
		return;

	// 여는 버튼이 없으면 접지 않는다
	const bool bVisible = bOpenPalette || !Btn_HairColor;
	HairPalette->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

void ULB_AppearancePageWidget::HandleHairColorClicked()
{
	PlayUISound(TAG_Sound_UI_Click);

	const bool bOpenPalette = HairPalette && HairPalette->GetVisibility() == ESlateVisibility::Collapsed;
	SetPaletteOpen(bOpenPalette);
	if (bOpenPalette)
		FocusView(ELB_PreviewView::Hair);
}

void ULB_AppearancePageWidget::HandleHairColorPicked(FLinearColor Color)
{
	Appearance.bUseHairColor = true;
	Appearance.HairColor = Color;

	FocusView(ELB_PreviewView::Hair);
	ApplyToPreview();
	RefreshHairControls();
}

void ULB_AppearancePageWidget::HandleHairColorResetClicked()
{
	const FLB_AppearanceData Defaults;
	Appearance.bUseHairColor = false;
	Appearance.HairColor = Defaults.HairColor;

	PlayUISound(TAG_Sound_UI_Click);
	ApplyToPreview();
	RefreshControls();
}

void ULB_AppearancePageWidget::HandleSkinColorPicked(FLinearColor Color)
{
	Appearance.bUseSkinColor = true;
	Appearance.SkinColor = Color;

	// 얼굴을 보든 전신을 보든 피부가 보이므로 시점은 그대로 둔다
	ApplyToPreview();
	RefreshSkinControls();
}

void ULB_AppearancePageWidget::HandleSkinColorResetClicked()
{
	const FLB_AppearanceData Defaults;
	Appearance.bUseSkinColor = false;
	Appearance.SkinColor = Defaults.SkinColor;

	PlayUISound(TAG_Sound_UI_Click);
	ApplyToPreview();
	RefreshSkinControls();
}

void ULB_AppearancePageWidget::HandleResetAllClicked()
{
	Appearance = FLB_AppearanceData();

	PlayUISound(TAG_Sound_UI_Click);
	ApplyToPreview();
	RefreshControls();
}

// =====================================================================
// 프리뷰 시점
// =====================================================================

void ULB_AppearancePageWidget::FocusView(ELB_PreviewView NewView)
{
	if (!IsValid(Preview))
		return;

	// 얼굴은 만질 때마다 항상 얼굴 확대로 맞춘다
	const bool bSameView = FocusedView.IsSet() && FocusedView.GetValue() == NewView;
	if (bSameView && NewView != ELB_PreviewView::Face)
		return;

	FocusedView = NewView;
	Preview->SetView(NewView);
}

void ULB_AppearancePageWidget::HandleViewFaceClicked()
{
	PlayUISound(TAG_Sound_UI_Click);
	FocusedView.Reset();
	FocusView(ELB_PreviewView::Face);
}

void ULB_AppearancePageWidget::HandleViewBodyClicked()
{
	PlayUISound(TAG_Sound_UI_Click);
	FocusedView.Reset();
	FocusView(ELB_PreviewView::Body);
}

FReply ULB_AppearancePageWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const bool bOnPreview = Img_Preview && Img_Preview->GetCachedGeometry().IsUnderLocation(InMouseEvent.GetScreenSpacePosition());
	if (bOnPreview && IsValid(Preview) && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bDragging = true;
		// PreventThrottling: 누르고 있는 동안 에디터가 게임 화면 갱신을 멈추지 않게
		return FReply::Handled().CaptureMouse(TakeWidget()).PreventThrottling();
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply ULB_AppearancePageWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDragging && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bDragging = false;
		return FReply::Handled().ReleaseMouseCapture();
	}

	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

FReply ULB_AppearancePageWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDragging && IsValid(Preview))
	{
		Preview->AddYaw(-InMouseEvent.GetCursorDelta().X * RotateSpeed);
		return FReply::Handled();
	}

	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply ULB_AppearancePageWidget::NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const bool bOnPreview = Img_Preview && Img_Preview->GetCachedGeometry().IsUnderLocation(InMouseEvent.GetScreenSpacePosition());
	if (bOnPreview && IsValid(Preview))
	{
		Preview->AddZoom(InMouseEvent.GetWheelDelta() * ZoomStep);
		return FReply::Handled();
	}

	return Super::NativeOnMouseWheel(InGeometry, InMouseEvent);
}

void ULB_AppearancePageWidget::NativeOnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent)
{
	bDragging = false;
	Super::NativeOnMouseCaptureLost(CaptureLostEvent);
}

void ULB_AppearancePageWidget::PlayUISound(const FGameplayTag& SoundTag) const
{
	if (ULB_SoundSubsystem* Sound = ULB_SoundSubsystem::Get(this))
		Sound->PlayUISound(SoundTag);
}

#undef LOCTEXT_NAMESPACE
