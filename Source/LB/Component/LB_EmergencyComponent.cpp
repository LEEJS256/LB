// LB_EmergencyComponent.cpp
#include "LB_EmergencyComponent.h"
#include "AbilitySystemComponent.h"
#include "Component/LB_ReviveComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "PlayerState/LB_PlayerState.h"
#include "TimerManager.h"
#include "Utility/LB_NativeGameplayTag.h"

ULB_EmergencyComponent::ULB_EmergencyComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

ULB_EmergencyComponent* ULB_EmergencyComponent::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
	if (!GS)
		return nullptr;

	return GS->FindComponentByClass<ULB_EmergencyComponent>();
}

void ULB_EmergencyComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ULB_EmergencyComponent, Emergency);
	DOREPLIFETIME(ULB_EmergencyComponent, DrainPerSecond);
	DOREPLIFETIME(ULB_EmergencyComponent, EmergencyServerTime);
	DOREPLIFETIME(ULB_EmergencyComponent, DownedCount);
	DOREPLIFETIME(ULB_EmergencyComponent, bDepleted);
}

void ULB_EmergencyComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!GetOwner() || !GetOwner()->HasAuthority())
		return;

	Emergency = MaxEmergency;
	LastUpdateTime = GetWorld()->GetTimeSeconds();
	GetWorld()->GetTimerManager().SetTimer(UpdateTimer, this, &ThisClass::ServerUpdate, UpdateInterval, true);
}

void ULB_EmergencyComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
		World->GetTimerManager().ClearTimer(UpdateTimer);

	Super::EndPlay(EndPlayReason);
}

float ULB_EmergencyComponent::GetPredictedEmergencyRatio() const
{
	if (MaxEmergency <= 0.f)
		return 0.f;

	float Value = Emergency;

	const UWorld* World = GetWorld();
	const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
	if (GS && !bDepleted)
	{
		// 복제 주기 사이를 메워서 바가 뚝뚝 끊기지 않게 한다. 다음 복제값이 오면 다시 맞춰진다
		const double Elapsed = FMath::Max(0.0, GS->GetServerWorldTimeSeconds() - EmergencyServerTime);
		Value -= DrainPerSecond * static_cast<float>(FMath::Min(Elapsed, 1.0));
	}

	return FMath::Clamp(Value / MaxEmergency, 0.f, 1.f);
}

void ULB_EmergencyComponent::AddEmergency(float Amount)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
		return;

	Emergency = FMath::Clamp(Emergency + Amount, 0.f, MaxEmergency);
	if (const AGameStateBase* GS = GetWorld()->GetGameState())
		EmergencyServerTime = GS->GetServerWorldTimeSeconds();
}

void ULB_EmergencyComponent::ResetEmergency()
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
		return;

	bDepleted = false;
	bWiped = false;
	AddEmergency(MaxEmergency);
	OnRep_Depleted();
}

void ULB_EmergencyComponent::NotifyDownedChanged()
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
		return;

	// 타이머 주기를 기다리지 않고 바로 인원/감소량을 갱신
	ServerUpdate();
}

void ULB_EmergencyComponent::ServerUpdate()
{
	UWorld* World = GetWorld();
	const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
	if (!GS)
		return;

	const double Now = World->GetTimeSeconds();
	const float DeltaTime = static_cast<float>(Now - LastUpdateTime);
	LastUpdateTime = Now;

	int32 NewDowned = 0;
	int32 Total = 0;
	RecountDowned(NewDowned, Total);

	if (NewDowned != DownedCount)
	{
		DownedCount = NewDowned;
		OnRep_DownedCount();
	}

	// 전멸 체크 (게이지와 별개)
	if (bWipeWhenAllDowned && Total > 0 && NewDowned >= Total)
	{
		if (!bWiped)
		{
			bWiped = true;
			OnPartyWiped.Broadcast();
		}
	}
	else
	{
		bWiped = false;
	}

	if (bDepleted)
	{
		DrainPerSecond = 0.f;
		return;
	}

	DrainPerSecond = NewDowned > 0 ? GetDrainForCount(NewDowned) : -RegenPerSecond;

	if (!FMath::IsNearlyZero(DrainPerSecond))
	{
		Emergency = FMath::Clamp(Emergency - DrainPerSecond * DeltaTime, 0.f, MaxEmergency);
		EmergencyServerTime = GS->GetServerWorldTimeSeconds();
	}

	if (Emergency <= 0.f && NewDowned > 0)
		HandleDepleted();
}

void ULB_EmergencyComponent::RecountDowned(int32& OutDowned, int32& OutTotal) const
{
	OutDowned = 0;
	OutTotal = 0;

	const AGameStateBase* GS = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (!GS)
		return;

	for (APlayerState* PS : GS->PlayerArray)
	{
		const ALB_PlayerState* LBPS = Cast<ALB_PlayerState>(PS);
		if (!LBPS || LBPS->IsSpectator())
			continue;

		const UAbilitySystemComponent* ASC = LBPS->GetAbilitySystemComponent();
		if (!ASC)
			continue;

		++OutTotal;
		if (ASC->HasMatchingGameplayTag(TAG_State_Death))
			++OutDowned;
	}
}

float ULB_EmergencyComponent::GetDrainForCount(int32 Count) const
{
	if (DrainPerSecondByDownedCount.Num() == 0)
		return 0.f;

	const int32 Index = FMath::Clamp(Count, 0, DrainPerSecondByDownedCount.Num() - 1);
	return DrainPerSecondByDownedCount[Index];
}

void ULB_EmergencyComponent::HandleDepleted()
{
	bDepleted = true;
	DrainPerSecond = 0.f;
	Emergency = 0.f;

	// 지금 쓰러져 있는 플레이어는 더 이상 부활할 수 없다
	if (const AGameStateBase* GS = GetWorld()->GetGameState())
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			ULB_ReviveComponent* Revive = ULB_ReviveComponent::FindForPlayerState(PS);
			if (Revive && Revive->IsDowned())
				Revive->SetReviveLocked(true);
		}
	}

	OnRep_Depleted();
}

void ULB_EmergencyComponent::OnRep_DownedCount()
{
	OnDownedCountChanged.Broadcast(DownedCount);
}

void ULB_EmergencyComponent::OnRep_Depleted()
{
	if (bDepleted)
		OnEmergencyDepleted.Broadcast();
}
