// Fill out your copyright notice in the Description page of Project Settings.


#include "Subsystem/LB_HitStopSubsystem.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"

namespace
{
	constexpr float MaxHitStopDuration = 0.5f;

	USkeletalMeshComponent* FindHitStopMesh(AActor* Actor)
	{
		if (!IsValid(Actor))
			return nullptr;

		if (const ACharacter* Character = Cast<ACharacter>(Actor))
			return Character->GetMesh();

		return Actor->FindComponentByClass<USkeletalMeshComponent>();
	}
}

ULB_HitStopSubsystem* ULB_HitStopSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	return World ? World->GetSubsystem<ULB_HitStopSubsystem>() : nullptr;
}

bool ULB_HitStopSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void ULB_HitStopSubsystem::ApplyHitStop(AActor* Actor, float Duration, float AnimRate)
{
	if (Duration <= 0.f)
		return;

	USkeletalMeshComponent* Mesh = FindHitStopMesh(Actor);
	UWorld* World = GetWorld();
	if (!Mesh || !World)
		return;

	Duration = FMath::Min(Duration, MaxHitStopDuration);
	AnimRate = FMath::Clamp(AnimRate, 0.f, 1.f);

	FTimerManager& TimerManager = World->GetTimerManager();
	const TWeakObjectPtr<USkeletalMeshComponent> WeakMesh(Mesh);

	if (FHitStopEntry* Existing = Entries.Find(WeakMesh))
	{
		// 이미 멈칫 중이면 원래 배속은 유지하고, 남은 시간이 더 짧을 때만 늘린다
		const float Remaining = TimerManager.GetTimerRemaining(Existing->TimerHandle);
		if (Remaining >= Duration)
			return;

		Mesh->GlobalAnimRateScale = AnimRate;
		TimerManager.SetTimer(Existing->TimerHandle,
		                      FTimerDelegate::CreateUObject(this, &ThisClass::RestoreMesh, WeakMesh), Duration, false);
		return;
	}

	FHitStopEntry& Entry = Entries.Add(WeakMesh);
	Entry.OriginalRate = Mesh->GlobalAnimRateScale;
	Mesh->GlobalAnimRateScale = AnimRate;
	TimerManager.SetTimer(Entry.TimerHandle, FTimerDelegate::CreateUObject(this, &ThisClass::RestoreMesh, WeakMesh),
	                      Duration, false);
}

void ULB_HitStopSubsystem::RestoreMesh(TWeakObjectPtr<USkeletalMeshComponent> WeakMesh)
{
	FHitStopEntry Entry;
	if (!Entries.RemoveAndCopyValue(WeakMesh, Entry))
		return;

	if (USkeletalMeshComponent* Mesh = WeakMesh.Get())
	{
		Mesh->GlobalAnimRateScale = Entry.OriginalRate;
	}
}

void ULB_HitStopSubsystem::Deinitialize()
{
	// 월드가 내려갈 때 남아 있는 히트스톱은 원래 배속으로 되돌리고 타이머 정리
	UWorld* World = GetWorld();
	for (TPair<TWeakObjectPtr<USkeletalMeshComponent>, FHitStopEntry>& Pair : Entries)
	{
		if (USkeletalMeshComponent* Mesh = Pair.Key.Get())
		{
			Mesh->GlobalAnimRateScale = Pair.Value.OriginalRate;
		}

		if (World)
		{
			World->GetTimerManager().ClearTimer(Pair.Value.TimerHandle);
		}
	}
	Entries.Empty();

	Super::Deinitialize();
}
