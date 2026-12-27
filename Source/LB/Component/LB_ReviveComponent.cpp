// LB_ReviveComponent.cpp
#include "Component/LB_ReviveComponent.h"

#include "AbilitySystemComponent.h"
#include "LB_EmergencyComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "PlayerState/LB_PlayerState.h"
#include "TimerManager.h"
#include "Utility/LB_NativeGameplayTag.h"

ULB_ReviveComponent::ULB_ReviveComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

ULB_ReviveComponent* ULB_ReviveComponent::FindForPlayerState(const APlayerState* PS)
{
	return PS ? PS->FindComponentByClass<ULB_ReviveComponent>() : nullptr;
}

ULB_ReviveComponent* ULB_ReviveComponent::FindForActor(const AActor* Actor)
{
	if (const APlayerState* PS = Cast<APlayerState>(Actor))
		return FindForPlayerState(PS);

	if (const APawn* Pawn = Cast<APawn>(Actor))
		return FindForPlayerState(Pawn->GetPlayerState());

	return nullptr;
}

void ULB_ReviveComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ULB_ReviveComponent, ReviveProgress);
	DOREPLIFETIME(ULB_ReviveComponent, HelperCount);
	DOREPLIFETIME(ULB_ReviveComponent, bReviveLocked);
}

void ULB_ReviveComponent::BeginPlay()
{
	Super::BeginPlay();

	// ASC는 PlayerState 소유라 BeginPlay 시점에 이미 있다 (서버/클라 둘 다 바인딩)
	if (UAbilitySystemComponent* ASC = GetASC())
	{
		DeathTagHandle = ASC->RegisterGameplayTagEvent(TAG_State_Death, EGameplayTagEventType::NewOrRemoved)
		                    .AddUObject(this, &ThisClass::OnDeathTagChanged);
	}
}

void ULB_ReviveComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAbilitySystemComponent* ASC = GetASC())
		ASC->RegisterGameplayTagEvent(TAG_State_Death, EGameplayTagEventType::NewOrRemoved).Remove(DeathTagHandle);

	if (UWorld* World = GetWorld())
		World->GetTimerManager().ClearTimer(DecayTimer);

	Super::EndPlay(EndPlayReason);
}

UAbilitySystemComponent* ULB_ReviveComponent::GetASC() const
{
	const ALB_PlayerState* PS = GetOwnerPS();
	return PS ? PS->GetAbilitySystemComponent() : nullptr;
}

ALB_PlayerState* ULB_ReviveComponent::GetOwnerPS() const
{
	return Cast<ALB_PlayerState>(GetOwner());
}

bool ULB_ReviveComponent::IsDowned() const
{
	const UAbilitySystemComponent* ASC = GetASC();
	return ASC && ASC->HasMatchingGameplayTag(TAG_State_Death);
}

#pragma region Input
void ULB_ReviveComponent::HandleReviveInput()
{
	UAbilitySystemComponent* ASC = GetASC();
	if (!ASC)
		return;

	const double Now = GetWorld()->GetTimeSeconds();

	// 1) 내가 쓰러져 있으면 내 게이지를 연타
	if (IsDowned())
	{
		if (bReviveLocked)
			return;

		ServerMashSelf();
		return;
	}

	// 2) 이미 돕는 중이면 그 대상에게 연타
	if (ASC->HasMatchingGameplayTag(TAG_State_Action_Revive))
	{
		if (!AssistTarget.IsValid())
			return;

		LastAssistMashTime = Now;
		ServerMashAssist(AssistTarget.Get());
		return;
	}

	// 3) 곁에 쓰러진 아군이 있으면 돕기 GA 시작 (첫 입력도 연타 1회로 친다)
	if (!FindAssistTarget())
		return;

	const FGameplayTagContainer AssistTags(TAG_Ability_ReviveAssist);
	if (!ASC->TryActivateAbilitiesByTag(AssistTags))
		return;

	// LocalPredicted라 로컬 ActivateAbility는 여기서 동기 실행됨 → AssistTarget이 채워져 있다
	if (!AssistTarget.IsValid())
		return;

	LastAssistMashTime = Now;
	ServerMashAssist(AssistTarget.Get());
}
#pragma endregion

#pragma region Assist
ALB_PlayerState* ULB_ReviveComponent::FindAssistTarget() const
{
	const ALB_PlayerState* MyPS = GetOwnerPS();
	const APawn* MyPawn = MyPS ? MyPS->GetPawn() : nullptr;
	const AGameStateBase* GS = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (!MyPawn || !GS)
		return nullptr;

	ALB_PlayerState* Best = nullptr;
	float BestDistSq = FMath::Square(AssistRadius);

	for (APlayerState* PS : GS->PlayerArray)
	{
		ALB_PlayerState* Other = Cast<ALB_PlayerState>(PS);
		if (!Other || Other == MyPS)
			continue;

		const ULB_ReviveComponent* OtherRevive = FindForPlayerState(Other);
		if (!OtherRevive || !OtherRevive->IsDowned() || OtherRevive->IsReviveLocked())
			continue;

		const APawn* OtherPawn = Other->GetPawn();
		if (!OtherPawn)
			continue;

		// 벨트스크롤: 높이(Z)는 무시하고 화면 좌우(X) + 깊이(Y)로만 거리 판단
		const float DistSq = FVector::DistSquared2D(MyPawn->GetActorLocation(), OtherPawn->GetActorLocation());
		if (DistSq <= BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Other;
		}
	}

	return Best;
}

bool ULB_ReviveComponent::IsInAssistRange(const ALB_PlayerState* Target, float Tolerance) const
{
	const ALB_PlayerState* MyPS = GetOwnerPS();
	const APawn* MyPawn = MyPS ? MyPS->GetPawn() : nullptr;
	const APawn* TargetPawn = Target ? Target->GetPawn() : nullptr;
	if (!MyPawn || !TargetPawn)
		return false;

	const float Range = AssistRadius * Tolerance;
	return FVector::DistSquared2D(MyPawn->GetActorLocation(), TargetPawn->GetActorLocation()) <= FMath::Square(Range);
}

void ULB_ReviveComponent::SetAssistTarget(ALB_PlayerState* Target)
{
	AssistTarget = Target;
	LastAssistMashTime = GetWorld()->GetTimeSeconds();
}
#pragma endregion

#pragma region Server
void ULB_ReviveComponent::ServerMashSelf_Implementation()
{
	if (!IsDowned() || bReviveLocked)
		return;

	const double Now = GetWorld()->GetTimeSeconds();
	if (Now - LastSelfMashTime < MinMashInterval)
		return;

	LastSelfMashTime = Now;
	AddProgress_Server(SelfMashAmount, nullptr);
}

void ULB_ReviveComponent::ServerMashAssist_Implementation(ALB_PlayerState* Target)
{
	// 이 함수는 "돕는 사람"의 컴포넌트에서 실행된다
	ALB_PlayerState* Helper = GetOwnerPS();
	UAbilitySystemComponent* HelperASC = GetASC();
	if (!Helper || !HelperASC || !Target || Target == Helper)
		return;

	// 돕는 사람: 살아있고, 서버에서도 GA_ReviveAssist가 켜져 있어야 함
	if (HelperASC->HasMatchingGameplayTag(TAG_State_Death) || !HelperASC->HasMatchingGameplayTag(TAG_State_Action_Revive))
		return;

	// 위치 오차를 감안해 약간 여유 (1.2배)
	if (!IsInAssistRange(Target, 1.2f))
		return;

	ULB_ReviveComponent* TargetRevive = FindForPlayerState(Target);
	if (!TargetRevive)
		return;

	LastAssistMashTime = GetWorld()->GetTimeSeconds();
	TargetRevive->AddProgress_Server(TargetRevive->AssistMashAmount, Helper);
}

void ULB_ReviveComponent::AddProgress_Server(float Amount, ALB_PlayerState* Helper)
{
	if (!IsDowned() || bReviveLocked || bReviveTriggered)
		return;

	const double Now = GetWorld()->GetTimeSeconds();

	if (Helper)
	{
		double& Last = HelperLastMashTime.FindOrAdd(Helper, -1000.0);
		if (Now - Last < MinMashInterval)
			return;

		Last = Now;
	}

	LastAnyMashTime = Now;
	ReviveProgress = FMath::Clamp(ReviveProgress + Amount, 0.f, 1.f);
	OnRep_ReviveProgress();

	if (ReviveProgress >= 1.f)
		TriggerRevive_Server();
}

void ULB_ReviveComponent::ServerDecayTick()
{
	const double Now = GetWorld()->GetTimeSeconds();
	const float DeltaTime = static_cast<float>(Now - LastDecayTime);
	LastDecayTime = Now;

	// 돕는 인원 집계 (최근 HelperActiveWindow 안에 연타한 아군)
	int32 NewHelperCount = 0;
	for (auto It = HelperLastMashTime.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			It.RemoveCurrent();
			continue;
		}
		if (Now - It.Value() <= HelperActiveWindow)
			++NewHelperCount;
	}

	bool bChanged = NewHelperCount != HelperCount;
	HelperCount = NewHelperCount;

	if (!bReviveTriggered && Now - LastAnyMashTime > DecayDelay && ReviveProgress > 0.f)
	{
		ReviveProgress = FMath::Max(0.f, ReviveProgress - DecayPerSecond * DeltaTime);
		bChanged = true;
	}

	if (bChanged)
		OnRep_ReviveProgress();
}

void ULB_ReviveComponent::TriggerRevive_Server()
{
	UAbilitySystemComponent* ASC = GetASC();
	if (!ASC)
		return;

	bReviveTriggered = true;

	// 마지막으로 도와준 아군을 Instigator로 (없으면 본인)
	AActor* Instigator = GetOwnerPS();
	double BestTime = -1000.0;
	for (const TPair<TWeakObjectPtr<ALB_PlayerState>, double>& Pair : HelperLastMashTime)
	{
		if (Pair.Key.IsValid() && Pair.Value > BestTime)
		{
			BestTime = Pair.Value;
			Instigator = Pair.Key.Get();
		}
	}

	FGameplayEventData Payload;
	Payload.EventTag   = TAG_Event_Revive;
	Payload.Instigator = Instigator;
	Payload.Target     = ASC->GetAvatarActor();
	ASC->HandleGameplayEvent(TAG_Event_Revive, &Payload);   // → ULB_GA_Revive
}

void ULB_ReviveComponent::ResetProgress_Server()
{
	ReviveProgress = 0.f;
	HelperCount = 0;
	HelperLastMashTime.Reset();
	bReviveTriggered = false;
	LastAnyMashTime = -1000.0;
	OnRep_ReviveProgress();
}

void ULB_ReviveComponent::SetReviveLocked(bool bLocked)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
		return;

	bReviveLocked = bLocked;
}

void ULB_ReviveComponent::OnDeathTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	// 클라: 돕던 대상이 일어났을 때 등은 GA_ReviveAssist가 스스로 끝낸다. 서버만 상태를 관리
	if (!GetOwner() || !GetOwner()->HasAuthority())
		return;

	ResetProgress_Server();

	UWorld* World = GetWorld();
	if (NewCount > 0)
	{
		LastDecayTime = World->GetTimeSeconds();
		World->GetTimerManager().SetTimer(DecayTimer, this, &ThisClass::ServerDecayTick, UpdateInterval, true);

		// 게이지가 이미 바닥이면 쓰러지는 즉시 부활 불가
		const ULB_EmergencyComponent* Emergency = ULB_EmergencyComponent::Get(this);
		bReviveLocked = Emergency && Emergency->IsDepleted();
	}
	else
	{
		World->GetTimerManager().ClearTimer(DecayTimer);
		bReviveLocked = false;
	}

	if (ULB_EmergencyComponent* Emergency = ULB_EmergencyComponent::Get(this))
		Emergency->NotifyDownedChanged();
}
#pragma endregion

void ULB_ReviveComponent::OnRep_ReviveProgress()
{
	OnReviveProgressChanged.Broadcast(ReviveProgress, HelperCount);
}
