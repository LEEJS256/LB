#include "LB_QuickSlot.h"

#include "UI/Slate/SLB_QuickSlot.h"
#include "Component/LB_InventoryComponent.h"
#include "Data/LB_DA_ItemInfo.h"
#include "PaperSprite.h"
#include "Data/LB_DA_SkillInfo.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Subsystem/LB_GISubsystem_Data.h"
#include "Utility/LB_NativeGameplayTag.h"

namespace
{
	// 쿨타임이 이보다 많이 남았는데 사라졌으면(서버가 발동을 거절한 경우 등) 끝난 게 아니므로 반짝이지 않는다
	constexpr float ReadyFlashMaxRemaining = 0.3f;
}

ULB_QuickSlot::ULB_QuickSlot(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ItemTooltipClass = FindDefaultTooltipClass();

	HoverSound = TAG_Sound_UI_Hover;
	ClickSound = TAG_Sound_UI_Click;
	DragSound = TAG_Sound_UI_Drag;
	DropSound = TAG_Sound_UI_Drop;
	ClearSound = TAG_Sound_UI_Unequip;
}

TSharedRef<SLB_SquareBox> ULB_QuickSlot::CreateSquareBox()
{
	return SNew(SLB_QuickSlot)
		.Group(LBSlotGroup::FromQuickSlotType(SlotType))
		.SlotIndex(SlotIndex)
		.HotkeyText(HotkeyText)
		.HotkeyStyle(HotkeyStyle)
		.CountStyle(CountStyle)
		.OnSlotDropped(FLB_OnSlotDropped::CreateUObject(this, &ULB_QuickSlot::HandleSlotDropped))
		.OnClearRequested(FLB_OnQuickSlotClear::CreateUObject(this, &ULB_QuickSlot::HandleClearRequested))
		.OnHovered(FSimpleDelegate::CreateUObject(this, &ULB_QuickSlot::HandleHovered))
		.OnClicked(FSimpleDelegate::CreateUObject(this, &ULB_QuickSlot::HandleClicked))
		.OnDragStarted(FSimpleDelegate::CreateUObject(this, &ULB_QuickSlot::HandleDragStarted));
}

TSharedPtr<SLB_QuickSlot> ULB_QuickSlot::GetQuickSlotBox() const
{
	return StaticCastSharedPtr<SLB_QuickSlot>(MySquareBox);
}

void ULB_QuickSlot::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyState();
}

const ULB_DA_ItemInfo* ULB_QuickSlot::GetCurrentItemInfo() const
{
	if (SlotType != ELB_QuickSlotType::Item || !Component.IsValid())
	{
		return nullptr;
	}

	const FLB_QuickSlotEntry Entry = Component->GetEntry(SlotType, SlotIndex);
	if (Entry.ItemCode.IsNone())
	{
		return nullptr;
	}

	const ULB_GISubsystem_Data* Data = ULB_GISubsystem_Data::Get_Subsystem_Data(this);
	return Data ? Data->GetItemInfo(Entry.ItemCode) : nullptr;
}


void ULB_QuickSlot::Setup(ELB_QuickSlotType InType, int32 InIndex, const FText& InHotkeyText)
{
	SlotType = InType;
	SlotIndex = InIndex;
	HotkeyText = InHotkeyText;
	ApplyState();
}

void ULB_QuickSlot::BindToComponent(ULB_QuickSlotComponent* InComponent)
{
	if (Component.IsValid())
	{
		Component->OnQuickSlotUpdated.RemoveDynamic(this, &ULB_QuickSlot::HandleQuickSlotUpdated);
		Component->OnSlotChanged.RemoveDynamic(this, &ULB_QuickSlot::HandleSlotChanged);
	}

	Component = InComponent;

	if (Component.IsValid())
	{
		Component->OnQuickSlotUpdated.AddUniqueDynamic(this, &ULB_QuickSlot::HandleQuickSlotUpdated);
		Component->OnSlotChanged.AddUniqueDynamic(this, &ULB_QuickSlot::HandleSlotChanged);

		// 바인딩 직후 초기 상태 갱신
		RefreshFromComponent();
	}
}

void ULB_QuickSlot::SetTextStyles(const FLB_QuickSlotTextStyle& InHotkeyStyle,
                                  const FLB_QuickSlotTextStyle& InCountStyle)
{
	HotkeyStyle = InHotkeyStyle;
	CountStyle = InCountStyle;
	ApplyState();
}

void ULB_QuickSlot::SetCooldownPercent(float InPercent)
{
	CooldownPercent = InPercent;
	if (const TSharedPtr<SLB_QuickSlot> Box = GetQuickSlotBox())
	{
		Box->SetCooldownPercent(InPercent);
	}
	if (CooldownMID)
	{
		CooldownMID->SetScalarParameterValue(CooldownStyle.PercentParam, InPercent);
	}
}

void ULB_QuickSlot::SetCooldownStyle(const FLB_QuickSlotCooldownStyle& InStyle)
{
	CooldownStyle = InStyle;
	CooldownMID = nullptr; // 머티리얼이 바뀌었을 수 있으니 새로 만든다
	ApplyState();
}

void ULB_QuickSlot::SetCooldownText(const FText& InText)
{
	CooldownText = InText;
	if (const TSharedPtr<SLB_QuickSlot> Box = GetQuickSlotBox())
	{
		Box->SetCooldownText(InText);
	}
}

void ULB_QuickSlot::UpdateCooldown()
{
	if (SlotType != ELB_QuickSlotType::Skill || !Component.IsValid())
		return;

	// 칸의 스킬이 바뀌었으면(등록/교환/비우기) 이전 스킬의 쿨타임 기록은 버린다
	const FName SkillCode = Component->GetEntry(SlotType, SlotIndex).SkillCode;
	if (SkillCode != CooldownSkillCode)
	{
		CooldownSkillCode = SkillCode;
		LastCooldownRemaining = 0.f;
	}

	float Remaining = 0.f;
	float Duration = 0.f;
	if (Component->GetSkillCooldown(SlotIndex, Remaining, Duration))
	{
		LastCooldownRemaining = Remaining;
		SetCooldownPercent(FMath::Clamp(Remaining / Duration, 0.f, 1.f));

		// 1초 넘게 남으면 올림한 정수, 그 아래는 소수 첫째 자리
		const bool bShowDecimal = Remaining <= 1.f;
		const int32 Tenths = bShowDecimal ? FMath::CeilToInt(Remaining * 10.f) : FMath::CeilToInt(Remaining) * 10;
		if (Tenths != ShownCooldownTenths)
		{
			ShownCooldownTenths = Tenths;
			SetCooldownText(bShowDecimal && Tenths < 10
				                ? FText::FromString(FString::Printf(TEXT("0.%d"), Tenths))
				                : FText::AsNumber(Tenths / 10));
		}
		return;
	}

	if (CooldownPercent <= 0.f && ShownCooldownTenths == 0)
		return;

	// 방금 쿨타임이 끝남 (또는 칸이 바뀜)
	const bool bFinished = LastCooldownRemaining > 0.f && LastCooldownRemaining <= ReadyFlashMaxRemaining;
	LastCooldownRemaining = 0.f;
	ShownCooldownTenths = 0;
	SetCooldownPercent(0.f);
	SetCooldownText(FText::GetEmpty());

	if (!bFinished)
		return;

	if (const TSharedPtr<SLB_QuickSlot> Box = GetQuickSlotBox())
	{
		Box->PlayReadyFlash();
	}
}

void ULB_QuickSlot::UpdateCostState()
{
	if (SlotType != ELB_QuickSlotType::Skill || !Component.IsValid())
		return;

	const bool bNewLacking = !Component->CanAffordSkill(SlotIndex);
	if (bNewLacking == bCostLacking)
		return;

	bCostLacking = bNewLacking;
	if (const TSharedPtr<SLB_QuickSlot> Box = GetQuickSlotBox())
	{
		Box->SetCostLacking(bCostLacking);
	}
}

void ULB_QuickSlot::ApplyCooldownStyle()
{
	const TSharedPtr<SLB_QuickSlot> Box = GetQuickSlotBox();
	if (!Box.IsValid())
		return;

	if (!CooldownMID && CooldownStyle.Material)
	{
		CooldownMID = UMaterialInstanceDynamic::Create(CooldownStyle.Material, this);
	}

	if (CooldownMID)
	{
		CooldownMID->SetScalarParameterValue(CooldownStyle.PercentParam, CooldownPercent);

		FSlateBrush Brush;
		Brush.SetResourceObject(CooldownMID);
		Brush.DrawAs = ESlateBrushDrawType::Image;
		Brush.Tiling = ESlateBrushTileType::NoTile;
		Box->SetCooldownBrush(&Brush);
	}
	else
	{
		Box->SetCooldownBrush(nullptr);
	}

	Box->SetCooldownTextStyle(CooldownStyle.TextStyle);
	Box->SetCooldownText(CooldownText);
	Box->SetFlashStyle(CooldownStyle.FlashColor, CooldownStyle.FlashDuration);
	Box->SetCostLackingTint(CooldownStyle.NotEnoughCostTint);
	Box->SetCostLacking(bCostLacking);
}

void ULB_QuickSlot::HandleSlotChanged(ELB_QuickSlotType Type, int32 Index)
{
	if (Type == SlotType && Index == SlotIndex)
	{
		RefreshFromComponent();
	}
}

void ULB_QuickSlot::HandleQuickSlotUpdated(ELB_QuickSlotType InSlotType, int32 InSlotIndex, FName NewItemCode)
{
	if (SlotType == InSlotType && SlotIndex == InSlotIndex)
	{
		// TODO: NewItemCode에 맞춰 아이콘 텍스처 및 수량 텍스트 갱신
		RefreshFromComponent();
	}
}

void ULB_QuickSlot::HandleSlotDropped(FName SrcGroup, int32 SrcIndex, int32 DstIndex)
{
	PlaySlotSound(DropSound);
	OnSlotDropped.Broadcast(SlotType, SrcGroup, SrcIndex, DstIndex);
}

void ULB_QuickSlot::HandleClearRequested()
{
	if (Component.IsValid())
	{
		// 빈 칸 우클릭은 소리 없음
		const FLB_QuickSlotEntry Entry = Component->GetEntry(SlotType, SlotIndex);
		if (!Entry.ItemCode.IsNone() || !Entry.SkillCode.IsNone())
			PlaySlotSound(ClearSound);

		Component->ClearSlot(SlotType, SlotIndex);
	}
}

void ULB_QuickSlot::HandleHovered()
{
	PlaySlotSound(HoverSound);
}

void ULB_QuickSlot::HandleClicked()
{
	PlaySlotSound(ClickSound);
}

void ULB_QuickSlot::HandleDragStarted()
{
	PlaySlotSound(DragSound);
}

void ULB_QuickSlot::RefreshFromComponent()
{
	UPaperSprite* NewIcon = nullptr;
	int32 NewCount = 0;
	FText NewInfo;

	if (Component.IsValid())
	{
		const FLB_QuickSlotEntry Entry = Component->GetEntry(SlotType, SlotIndex);
		UE_LOG(LogTemp, Log, TEXT("[QuickSlot] Refresh Slot[%d] ItemCode: %s"), SlotIndex, *Entry.ItemCode.ToString());

		if (SlotType == ELB_QuickSlotType::Item && !Entry.ItemCode.IsNone())
		{
			ResolveItemVisual(Entry.ItemCode, NewIcon, NewCount, NewInfo);
		}
		else if (SlotType == ELB_QuickSlotType::Skill && !Entry.SkillCode.IsNone())
		{
			const ULB_GISubsystem_Data* Data = ULB_GISubsystem_Data::Get_Subsystem_Data(this);
			if (const ULB_DA_SkillInfo* Info = Data ? Data->GetSkillInfo(Entry.SkillCode) : nullptr)
			{
				NewIcon = Info->Icon.LoadSynchronous();
			}
		}
	}

	Icon = NewIcon;
	Count = NewCount;
	InfoText = NewInfo;
	ApplyState();
}

void ULB_QuickSlot::ApplyState()
{
	const TSharedPtr<SLB_QuickSlot> Box = GetQuickSlotBox();
	if (!Box.IsValid())
	{
		return;
	}

	Box->SetGroup(LBSlotGroup::FromQuickSlotType(SlotType));
	Box->SetSlotIndex(SlotIndex);
	Box->SetHotkeyText(HotkeyText);
	Box->SetHotkeyStyle(HotkeyStyle);
	Box->SetCountStyle(CountStyle);
	Box->SetInfoText(InfoText);
	Box->SetCooldownPercent(CooldownPercent);
	ApplyCooldownStyle();

	if (Icon)
	{
		FSlateBrush Brush;
		Brush.SetResourceObject(Icon);
		// PaperSprite는 GetSizeX가 없어서 아틀라스에서 잘라낸 영역 크기를 쓴다
		Brush.ImageSize = Icon->GetSlateAtlasData().GetSourceDimensions();
		Box->SetItem(Brush, Count);
		Box->SetDimmed(SlotType == ELB_QuickSlotType::Item && Count <= 0);
	}
	else
	{
		Box->ClearItem();
		Box->SetDimmed(false);
	}
}

void ULB_QuickSlot::ResolveItemVisual(FName ItemCode, UPaperSprite*& OutIcon, int32& OutCount, FText& OutInfo) const
{
	OutIcon = nullptr;
	OutCount = 0;
	OutInfo = FText::GetEmpty();

	const ULB_GISubsystem_Data* Data = ULB_GISubsystem_Data::Get_Subsystem_Data(this);
	const ULB_DA_ItemInfo* Info = Data ? Data->GetItemInfo(ItemCode) : nullptr;
	if (!Info)
	{
		UE_LOG(LogTemp, Warning, TEXT("[QuickSlot] ItemInfo not found for ItemCode: %s"), *ItemCode.ToString());
		return;
	}

	// 인벤토리 슬롯 엔트리와 같은 방식 (아이콘은 Soft라 동기 로드, 로드 후엔 캐시)
	OutIcon = Info->Icon.LoadSynchronous();
	
	OutInfo = FText::Format(FText::FromString(TEXT("{0}\n{1}")), Info->DisplayName, Info->Description);

	// 수량은 같은 PlayerState의 인벤토리에서 (스택 합계)
	if (Component.IsValid())
	{
		if (const AActor* Owner = Component->GetOwner())
		{
			if (const ULB_InventoryComponent* Inv = Owner->FindComponentByClass<ULB_InventoryComponent>())
			{
				OutCount = Inv->GetItemCount(ItemCode);
			}
		}
	}
}
