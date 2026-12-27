// LB_ReviveSlot.cpp
#include "UI/LB_ReviveSlot.h"

#include "AbilitySystemComponent.h"
#include "Component/LB_ReviveComponent.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PlayerState/LB_PlayerState.h"
#include "UI/SlateWidget/LB_NeonProgressBar.h"
\
void ULB_ReviveSlot::InitSlot(APlayerState* InPlayerState)
{
	TargetPS = InPlayerState;
	LastProgress = 0.f;
	bRoleInitialized = false;

	if (NameText && InPlayerState)
		NameText->SetText(FText::FromString(InPlayerState->GetPlayerName()));

	if (ProgressRing && !RingMID)
		RingMID = ProgressRing->GetDynamicMaterial();

	if (ReviveBar)
	{
		ReviveBar->SetPercent(0.f);
		ReviveBar->ResetTrail();
	}

	OnSetupPortrait(InPlayerState);
}

void ULB_ReviveSlot::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const ULB_ReviveComponent* TargetRevive = ULB_ReviveComponent::FindForPlayerState(TargetPS.Get());
	if (!TargetRevive)
		return;

	// 진행도
	const float Progress = TargetRevive->GetReviveProgress();
	if (ReviveBar)
		ReviveBar->SetPercent(Progress);

	if (RingMID)
		RingMID->SetScalarParameterValue(RingPercentParam, Progress);

	if (Progress > LastProgress + KINDA_SMALL_NUMBER)
		OnMashPulse(Progress, TargetRevive->GetHelperCount());

	LastProgress = Progress;

	// 안내 문구
	const ELB_ReviveSlotRole NewRole = ComputeRole(TargetRevive);
	if (bRoleInitialized && NewRole == CurrentRole)
		return;

	bRoleInitialized = true;
	CurrentRole = NewRole;

	if (HintText)
	{
		switch (NewRole)
		{
		case ELB_ReviveSlotRole::Self:      HintText->SetText(HintSelf); break;
		case ELB_ReviveSlotRole::CanAssist: HintText->SetText(HintCanAssist); break;
		case ELB_ReviveSlotRole::Assisting: HintText->SetText(HintAssisting); break;
		case ELB_ReviveSlotRole::Locked:    HintText->SetText(HintLocked); break;
		default:                            HintText->SetText(HintFar); break;
		}
	}

	OnRoleChanged(NewRole);
}

ELB_ReviveSlotRole ULB_ReviveSlot::ComputeRole(const ULB_ReviveComponent* TargetRevive) const
{
	if (TargetRevive->IsReviveLocked())
		return ELB_ReviveSlotRole::Locked;

	const APlayerController* PC = GetOwningPlayer();
	ALB_PlayerState* LocalPS = PC ? PC->GetPlayerState<ALB_PlayerState>() : nullptr;
	if (!LocalPS)
		return ELB_ReviveSlotRole::Far;

	if (LocalPS == TargetPS.Get())
		return ELB_ReviveSlotRole::Self;

	const ULB_ReviveComponent* LocalRevive = ULB_ReviveComponent::FindForPlayerState(LocalPS);
	if (!LocalRevive || LocalRevive->IsDowned())
		return ELB_ReviveSlotRole::Far;

	if (LocalRevive->GetAssistTarget() == TargetPS.Get())
		return ELB_ReviveSlotRole::Assisting;

	return LocalRevive->IsInAssistRange(Cast<ALB_PlayerState>(TargetPS.Get()))
		? ELB_ReviveSlotRole::CanAssist
		: ELB_ReviveSlotRole::Far;
}
