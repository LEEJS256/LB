// LB_GA_ReviveAssist.cpp
#include "LB_GA_ReviveAssist.h"

#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayTag.h"
#include "Character/LB_PlayerCharacter.h"
#include "Component/LB_ReviveComponent.h"
#include "Engine/World.h"
#include "PlayerState/LB_PlayerState.h"
#include "TimerManager.h"
#include "Utility/LB_NativeGameplayTag.h"

ULB_GA_ReviveAssist::ULB_GA_ReviveAssist()
{
	InstancingPolicy   = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	SetAssetTags(FGameplayTagContainer(TAG_Ability_ReviveAssist));

	ActivationOwnedTags.AddTag(TAG_State_Action_Revive);
	ActivationOwnedTags.AddTag(TAG_State_Block_Move);
	ActivationOwnedTags.AddTag(TAG_State_Block_Jump);

	// 다른 행동(평타/스킬/대쉬/스프린트) 중, 피격/사망/공중에서는 시작 불가
	ActivationBlockedTags.AddTag(TAG_State_Action);
	ActivationBlockedTags.AddTag(TAG_State_Hit);
	ActivationBlockedTags.AddTag(TAG_State_Death);
	ActivationBlockedTags.AddTag(TAG_State_Movement_InAir);

	CancelAbilitiesWithTag.AddTag(TAG_Ability_Sprint);
}

ULB_ReviveComponent* ULB_GA_ReviveAssist::GetMyReviveComponent() const
{
	// ASC Owner = PlayerState
	return ULB_ReviveComponent::FindForActor(GetOwningActorFromActorInfo());
}

bool ULB_GA_ReviveAssist::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
		return false;

	const ULB_ReviveComponent* Revive = ActorInfo ? ULB_ReviveComponent::FindForActor(ActorInfo->OwnerActor.Get()) : nullptr;
	if (!Revive)
		return false;

	return Revive->FindAssistTarget() != nullptr;
}

void ULB_GA_ReviveAssist::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	ULB_ReviveComponent* Revive = GetMyReviveComponent();
	ALB_PlayerState* Target = Revive ? Revive->FindAssistTarget() : nullptr;
	if (!Target)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// 서버/클라 각자 대상을 잡는다. 서버는 ServerMashAssist에서 거리/상태를 다시 검증
	Revive->SetAssistTarget(Target);
	FaceTarget();

	if (AssistMontage)
	{
		UAbilityTask_PlayMontageAndWait* Task =
			UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
				this, NAME_None, AssistMontage, 1.f, NAME_None, /*bStopWhenAbilityEnds*/ true);
		Task->ReadyForActivation();
	}

	// 피격되면 바로 중단 (HitReact의 Cancel 목록을 건드리지 않기 위해 GA가 직접 감시)
	UAbilityTask_WaitGameplayTagAdded* WaitHit =
		UAbilityTask_WaitGameplayTagAdded::WaitGameplayTagAdd(this, TAG_State_Hit);
	WaitHit->Added.AddDynamic(this, &ThisClass::OnHitTagAdded);
	WaitHit->ReadyForActivation();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(CheckTimer,
			FTimerDelegate::CreateUObject(this, &ThisClass::CheckContinue), CheckInterval, true);
	}
}

void ULB_GA_ReviveAssist::CheckContinue()
{
	const ULB_ReviveComponent* Revive = GetMyReviveComponent();
	const ALB_PlayerState* Target = Revive ? Revive->GetAssistTarget() : nullptr;
	const ULB_ReviveComponent* TargetRevive = ULB_ReviveComponent::FindForPlayerState(Target);

	bool bContinue = Revive && TargetRevive
		&& TargetRevive->IsDowned()
		&& !TargetRevive->IsReviveLocked()
		&& Revive->IsInAssistRange(Target, RangeTolerance);

	if (bContinue)
	{
		const double Now = GetWorld()->GetTimeSeconds();
		bContinue = Now - Revive->GetLastAssistMashTime() <= IdleTimeout;
	}

	if (!bContinue)
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void ULB_GA_ReviveAssist::FaceTarget() const
{
	// 쓰러진 아군 쪽을 바라보게 (Facing은 X 입력 부호로만 결정되므로 방향만 흉내)
	ALB_PlayerCharacter* Character = Cast<ALB_PlayerCharacter>(GetAvatarActorFromActorInfo());
	const ULB_ReviveComponent* Revive = GetMyReviveComponent();
	const ALB_PlayerState* Target = Revive ? Revive->GetAssistTarget() : nullptr;
	const APawn* TargetPawn = Target ? Target->GetPawn() : nullptr;
	if (!Character || !TargetPawn || !Character->IsLocallyControlled())
		return;

	const float DirX = TargetPawn->GetActorLocation().X - Character->GetActorLocation().X;
	if (FMath::Abs(DirX) < 1.f)
		return;

	// OwnedTags(Block.Move)가 ActivateAbility 전에 이미 붙어 있어서 AddMoveInput은 방향만 바꾸고 이동은 하지 않는다
	// (ALB_PlayerCharacter::SetFacing이 protected라 우회. public으로 열면 그걸로 교체)
	Character->AddMoveInput(FVector2D(DirX > 0.f ? 0.2f : -0.2f, 0.f));
}

void ULB_GA_ReviveAssist::OnHitTagAdded()
{
	CancelAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true);
}

void ULB_GA_ReviveAssist::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UWorld* World = GetWorld())
		World->GetTimerManager().ClearTimer(CheckTimer);

	if (ULB_ReviveComponent* Revive = GetMyReviveComponent())
		Revive->ClearAssistTarget();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
