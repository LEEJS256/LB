#include "LB_EquipSlot.h"

#include "UI/Slate/SLB_EquipSlot.h"
#include "PaperSprite.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Subsystem/LB_GISubsystem_Data.h"
#include "Utility/LB_NativeGameplayTag.h"

namespace
{
	FSlateBrush MakeIconBrush(UPaperSprite* InSprite)
	{
		FSlateBrush Brush;
		Brush.SetResourceObject(InSprite);   // 아틀라스 영역만 잘려서 그려진다
		Brush.ImageSize = InSprite->GetSlateAtlasData().GetSourceDimensions();
		return Brush;
	}
}

ULB_EquipSlot::ULB_EquipSlot(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ItemTooltipClass = FindDefaultTooltipClass();

	HoverSound = TAG_Sound_UI_Hover;
	ClickSound = TAG_Sound_UI_Click;
	DragSound = TAG_Sound_UI_Drag;
	EquipSound = TAG_Sound_UI_Equip;
	UnequipSound = TAG_Sound_UI_Unequip;
}

TSharedRef<SLB_SquareBox> ULB_EquipSlot::CreateSquareBox()
{
	return SNew(SLB_EquipSlot)
		.BoxSize(Style.BoxSize)
		.SlotKey(SlotKey)
		.Group(Group)
		.SlotIndex(SlotIndex)
		.OnEquipDropped(FLB_OnEquipSlotDropped::CreateUObject(this, &ULB_EquipSlot::HandleEquipDropped))
		.OnUnequip(FLB_OnEquipSlotUnequip::CreateUObject(this, &ULB_EquipSlot::HandleUnequip))
		.CanAcceptDrop(FLB_CanAcceptEquipDrop::CreateUObject(this, &ULB_EquipSlot::HandleCanAccept))
		.OnHovered(FSimpleDelegate::CreateUObject(this, &ULB_EquipSlot::HandleHovered))
		.OnClicked(FSimpleDelegate::CreateUObject(this, &ULB_EquipSlot::HandleClicked))
		.OnDragStarted(FSimpleDelegate::CreateUObject(this, &ULB_EquipSlot::HandleDragStarted));
}

TSharedPtr<SLB_EquipSlot> ULB_EquipSlot::GetEquipSlot() const
{
	return StaticCastSharedPtr<SLB_EquipSlot>(MySquareBox);
}

void ULB_EquipSlot::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyState();
}

UWidget* ULB_EquipSlot::GetItemTooltip()
{
	// 장착 중이면 기존 아이템 툴팁
	if (UWidget* ItemTip = Super::GetItemTooltip())
		return ItemTip;

	// 빈 칸이면 부위 이름만
	if (!EmptyTooltip)
	{
		EmptyTooltip = NewObject<UBorder>(this);
		EmptyTooltip->SetBrushColor(FLinearColor(0.02f, 0.05f, 0.08f, 0.9f));
		EmptyTooltip->SetPadding(FMargin(8.f, 4.f));

		EmptyTooltipText = NewObject<UTextBlock>(this);
		EmptyTooltip->SetContent(EmptyTooltipText);
	}

	EmptyTooltipText->SetText(SlotDisplayName.IsEmpty()
		? FText::FromName(SlotKey.SlotTag.GetTagName())
		: SlotDisplayName);
	return EmptyTooltip;
}

const ULB_DA_ItemInfo* ULB_EquipSlot::GetCurrentItemInfo() const
{
	if (ItemCode.IsNone())
	{
		return nullptr;
	}

	const ULB_GISubsystem_Data* Data = ULB_GISubsystem_Data::Get_Subsystem_Data(this);
	return Data ? Data->GetItemInfo(ItemCode) : nullptr;
}

void ULB_EquipSlot::ApplyState()
{
	const TSharedPtr<SLB_EquipSlot> Box = GetEquipSlot();
	if (!Box.IsValid())
	{
		return;
	}

	Box->SetSlotKey(SlotKey);
	Box->SetGroup(Group);
	Box->SetSlotIndex(SlotIndex);

	if (EmptyIcon)
	{
		Box->SetEmptyBrush(MakeIconBrush(EmptyIcon));
	}
	else
	{
		Box->ClearEmptyBrush();
	}

	if (Icon)
	{
		Box->SetItem(MakeIconBrush(Icon));
	}
	else
	{
		Box->ClearItem();
	}
}

void ULB_EquipSlot::SetItem(UPaperSprite* InIcon, FName InItemCode)
{
	// 다른 아이템으로 바뀐 경우만 장착음 (같은 아이템 재갱신은 무시)
	if (bReceivedFirstItemState && InItemCode != ItemCode)
		PlaySlotSound(EquipSound);
	bReceivedFirstItemState = true;

	Icon = InIcon;
	ItemCode = InItemCode;
	ApplyState();
}

void ULB_EquipSlot::ClearItem()
{
	if (bReceivedFirstItemState && !ItemCode.IsNone())
		PlaySlotSound(UnequipSound);
	bReceivedFirstItemState = true;

	Icon = nullptr;
	ItemCode = NAME_None;
	ApplyState();
}

void ULB_EquipSlot::SetEmptyIcon(UPaperSprite* InIcon)
{
	EmptyIcon = InIcon;
	ApplyState();
}

void ULB_EquipSlot::HandleEquipDropped(const FLB_EquipSlotKey& DstKey, FName SrcGroup, int32 SrcIndex)
{
	OnEquipDropped.Broadcast(DstKey, SrcGroup, SrcIndex);
}

void ULB_EquipSlot::HandleUnequip(const FLB_EquipSlotKey& Key)
{
	OnUnequip.Broadcast(Key);
}

void ULB_EquipSlot::HandleHovered()
{
	PlaySlotSound(HoverSound);
}

void ULB_EquipSlot::HandleClicked()
{
	PlaySlotSound(ClickSound);
}

void ULB_EquipSlot::HandleDragStarted()
{
	PlaySlotSound(DragSound);
}

bool ULB_EquipSlot::HandleCanAccept(const FLB_EquipSlotKey& DstKey, FName SrcGroup, int32 SrcIndex) const
{
	return CanAcceptDrop.IsBound() ? CanAcceptDrop.Execute(DstKey, SrcGroup, SrcIndex) : true;
}
