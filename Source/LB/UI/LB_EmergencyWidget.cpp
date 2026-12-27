// LB_EmergencyWidget.cpp
#include "UI/LB_EmergencyWidget.h"

#include "Component/LB_ReviveComponent.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Component/LB_EmergencyComponent.h"
#include "UI/LB_ReviveSlot.h"
#include "UI/SlateWidget/LB_NeonProgressBar.h"

void ULB_EmergencyWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (ContentRoot)
		// Collapsed로 접으면 위젯 크기가 0이 돼서 Slate가 그리지 않고 → NativeTick도 안 돌아 다시 못 켜진다.
		// 그래서 자리는 유지하고 안 보이기만 하는 Hidden을 쓴다
		ContentRoot->SetVisibility(bShowOnlyWhenDowned ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);

	bWidgetShown = !bShowOnlyWhenDowned;

	if (ReviveSlotBox)
		ReviveSlotBox->ClearChildren();
}

ULB_EmergencyComponent* ULB_EmergencyWidget::ResolveEmergency()
{
	if (!CachedEmergency.IsValid())
		CachedEmergency = ULB_EmergencyComponent::Get(this);

	return CachedEmergency.Get();
}

void ULB_EmergencyWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	ULB_EmergencyComponent* Emergency = ResolveEmergency();
	if (!Emergency)
		return;

	const int32 Downed = Emergency->GetDownedCount();
	if (Downed != LastDownedCount)
	{
		LastDownedCount = Downed;
		OnDownedCountChanged(Downed);
	}

	// 표시 여부
	const bool bWantShown = !bShowOnlyWhenDowned || Downed > 0 || Emergency->IsDepleted();
	if (bWantShown != bWidgetShown)
	{
		bWidgetShown = bWantShown;
		if (ContentRoot)
			ContentRoot->SetVisibility(bWidgetShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		OnEmergencyShown(bWidgetShown);
	}

	// 게이지 (클라 보간값)
	const float Ratio = Emergency->GetPredictedEmergencyRatio();
	if (EmergencyBar)
		EmergencyBar->SetPercent(Ratio);

	if (EmergencyText)
		EmergencyText->SetText(FText::AsPercent(Ratio));

	const bool bNowDanger = Ratio <= DangerRatio;
	if (bNowDanger != bWidgetDanger)
	{
		bWidgetDanger = bNowDanger;
		if (EmergencyBar)
			EmergencyBar->SetBarColor(bWidgetDanger ? DangerColor : NormalColor);
		OnDangerChanged(bWidgetDanger);
	}

	if (Emergency->IsDepleted() != bDepletedShown)
	{
		bDepletedShown = Emergency->IsDepleted();
		if (bDepletedShown)
			OnDepleted();
	}

	SyncReviveSlots();
}

void ULB_EmergencyWidget::SyncReviveSlots()
{
	if (!ReviveSlotBox || !ReviveSlotClass)
		return;

	const AGameStateBase* GS = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (!GS)
		return;

	// 지금 쓰러진 PlayerState 모음 (최대 4명이라 매 Tick 훑어도 충분)
	TSet<APlayerState*> DownedSet;
	for (APlayerState* PS : GS->PlayerArray)
	{
		const ULB_ReviveComponent* Revive = ULB_ReviveComponent::FindForPlayerState(PS);
		if (Revive && Revive->IsDowned())
			DownedSet.Add(PS);
	}

	// 일어났거나 나간 사람 슬롯 제거
	for (auto It = SlotMap.CreateIterator(); It; ++It)
	{
		if (!It.Key() || !DownedSet.Contains(It.Key()))
		{
			if (It.Value())
				It.Value()->RemoveFromParent();
			It.RemoveCurrent();
		}
	}

	// 새로 쓰러진 사람 슬롯 추가
	for (APlayerState* PS : DownedSet)
	{
		if (SlotMap.Contains(PS))
			continue;

		ULB_ReviveSlot* NewSlot = CreateWidget<ULB_ReviveSlot>(GetOwningPlayer(), ReviveSlotClass);
		if (!NewSlot)
			continue;

		ReviveSlotBox->AddChild(NewSlot);
		NewSlot->InitSlot(PS);
		SlotMap.Add(PS, NewSlot);
	}
}
