// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/GA/LB_GA_MonsterStomp.h"

#include "AbilitySystemComponent.h"
#include "Character/Monster/LB_MeleeMonster.h"
#include "CollisionQueryParams.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameplayEffectTypes.h"
#include "LB.h"
#include "Utility/LB_DamageUtility.h"
#include "Utility/LB_NativeGameplayTag.h"

namespace
{
	// 위를 향한다고 볼 최소 법선 Z (벽·천장 히트 제외)
	constexpr float StompMinGroundNormalZ = 0.5f;
}

bool ULB_GA_MonsterStomp::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	if (!HasValidStompConfig())
	{
		if (!bWarnedInvalidStomp)
		{
			bWarnedInvalidStomp = true;
			UE_LOG(LogLB, Warning, TEXT("%s: Stomp Radius/HeightTolerance/GroundTraceDistance must be finite and positive."), *GetName());
		}
		return false;
	}

	return true;
}

void ULB_GA_MonsterStomp::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	// 이전 실행 잔여 상태 정리 후 새 실행 기준으로 초기화
	EndTelegraph();
	bTelegraphLocked = false;
	bImpactConsumed = false;
	TelegraphCenter = FVector::ZeroVector;
	TelegraphRadius = 0.f;

	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void ULB_GA_MonsterStomp::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// 착지 전 취소·사망·Montage 중단에서도 예고만 제거. 이후 착지 호출은 IsActive/bImpactConsumed로 차단
	bImpactConsumed = true;
	EndTelegraph();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

bool ULB_GA_MonsterStomp::BeginTelegraph()
{
	if (!IsActive() || bTelegraphLocked || bImpactConsumed)
	{
		return false;
	}

	const FGameplayAbilityActorInfo* ActorInfo = GetCurrentActorInfo();
	if (!ActorInfo || !ActorInfo->IsNetAuthority() || !HasValidStompConfig())
	{
		return false;
	}

	UAbilitySystemComponent* ASC = ActorInfo->AbilitySystemComponent.Get();
	const ALB_MeleeMonster* MeleeMonster = Cast<ALB_MeleeMonster>(ActorInfo->AvatarActor.Get());
	if (!ASC || !MeleeMonster || MeleeMonster->IsDead() || ASC->HasMatchingGameplayTag(TAG_State_Death))
	{
		return false;
	}

	// 실행당 한 번만 고정 (실패해도 재시도하지 않음)
	bTelegraphLocked = true;

	FVector GroundCenter;
	if (!FindGroundCenter(MeleeMonster, GroundCenter))
	{
		UE_LOG(LogLB, Verbose, TEXT("%s: Stomp ground not found, ending execution without telegraph."), *GetName());
		bImpactConsumed = true;
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return false;
	}

	TelegraphCenter = GroundCenter;
	TelegraphRadius = Radius;

	FGameplayCueParameters CueParams;
	CueParams.Location = TelegraphCenter;
	CueParams.RawMagnitude = TelegraphRadius;
	CueParams.Instigator = const_cast<ALB_MeleeMonster*>(MeleeMonster);
	CueParams.EffectCauser = const_cast<ALB_MeleeMonster*>(MeleeMonster);
	CueParams.AbilityLevel = GetAbilityLevel();

	ASC->AddGameplayCue(TAG_GameplayCue_Monster_Stomp_Telegraph, CueParams);
	TelegraphCueASC = ASC;
	return true;
}

void ULB_GA_MonsterStomp::ApplyStompImpact()
{
	if (!IsActive() || !bTelegraphLocked || bImpactConsumed)
	{
		return;
	}

	// 질의 전에 소비 처리해 재진입·반복 호출에서도 한 번만 피해
	bImpactConsumed = true;

	// 착지 순간 예고 제거 (피해 성공 여부와 무관)
	EndTelegraph();

	const FGameplayAbilityActorInfo* ActorInfo = GetCurrentActorInfo();
	if (!ActorInfo || !ActorInfo->IsNetAuthority())
	{
		return;
	}

	UAbilitySystemComponent* SourceASC = ActorInfo->AbilitySystemComponent.Get();
	ALB_MeleeMonster* MeleeMonster = Cast<ALB_MeleeMonster>(ActorInfo->AvatarActor.Get());
	UWorld* World = MeleeMonster ? MeleeMonster->GetWorld() : nullptr;
	if (!SourceASC || !MeleeMonster || !World || MeleeMonster->IsDead() || SourceASC->HasMatchingGameplayTag(TAG_State_Death))
	{
		return;
	}

	const FVector Center = TelegraphCenter;
	const float ImpactRadius = TelegraphRadius;
	const float Tolerance = HeightTolerance;
	if (Center.ContainsNaN() || !FMath::IsFinite(ImpactRadius) || ImpactRadius <= 0.f || !FMath::IsFinite(Tolerance) || Tolerance < 0.f)
	{
		return;
	}

	// 원(XY)을 감싸는 상자로 후보를 한 번 조회하고 아래에서 정확히 거른다
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(LBMonsterStomp), false, MeleeMonster);
	const FCollisionShape Box = FCollisionShape::MakeBox(FVector(ImpactRadius, ImpactRadius, Tolerance + 1.f));
	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), Box, QueryParams);

	// 복수 컴포넌트가 걸려도 Actor당 한 번
	TSet<TWeakObjectPtr<AActor>> ProcessedActors;
	const float RadiusSq = FMath::Square(ImpactRadius);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		APawn* TargetPawn = Cast<APawn>(Overlap.GetActor());
		if (!IsValid(TargetPawn) || TargetPawn == MeleeMonster || !TargetPawn->IsPlayerControlled())
		{
			continue;
		}

		bool bAlreadyProcessed = false;
		ProcessedActors.Add(TargetPawn, &bAlreadyProcessed);
		if (bAlreadyProcessed)
		{
			continue;
		}

		const FVector TargetLocation = TargetPawn->GetActorLocation();
		if (TargetLocation.ContainsNaN())
		{
			continue;
		}

		// 보이는 원 경계 기준: 대상 XY 중심이 원 안이어야 함
		const float PlanarDistSq = FVector2D(TargetLocation.X - Center.X, TargetLocation.Y - Center.Y).SizeSquared();
		if (PlanarDistSq > RadiusSq)
		{
			continue;
		}

		// 대상 발 높이와 지면 중심의 높이 차
		float CollisionRadius = 0.f;
		float CollisionHalfHeight = 0.f;
		TargetPawn->GetSimpleCollisionCylinder(CollisionRadius, CollisionHalfHeight);
		const float FeetZ = TargetLocation.Z - CollisionHalfHeight;
		if (FMath::Abs(FeetZ - Center.Z) > Tolerance)
		{
			continue;
		}

		const FHitResult HitResult(TargetPawn, Overlap.GetComponent(), FVector(TargetLocation.X, TargetLocation.Y, FeetZ), FVector::UpVector);

		// 팀·생존·무적·Health 검사는 기존 피해 경로가 담당
		LBDamageUtility::ApplyHitDamage(SourceASC, TargetPawn, StompDamage, DamageEffectClass,
			GetAbilityLevel(), 1.f, HitResult, MeleeMonster, this);

		// 피해 처리 중 사망·취소로 실행이 끝났으면 중단
		if (!IsActive())
		{
			break;
		}
	}
}

void ULB_GA_MonsterStomp::EndTelegraph()
{
	// 먼저 비워서 재진입·중복 호출에도 한 번만 제거
	UAbilitySystemComponent* ASC = TelegraphCueASC.Get();
	TelegraphCueASC.Reset();

	if (ASC && ASC->GetOwnerRole() == ROLE_Authority)
	{
		ASC->RemoveGameplayCue(TAG_GameplayCue_Monster_Stomp_Telegraph);
	}
}

bool ULB_GA_MonsterStomp::HasValidStompConfig() const
{
	return FMath::IsFinite(Radius) && Radius > 0.f
		&& FMath::IsFinite(HeightTolerance) && HeightTolerance >= 0.f
		&& FMath::IsFinite(GroundTraceDistance) && GroundTraceDistance > 0.f;
}

bool ULB_GA_MonsterStomp::FindGroundCenter(const AActor* Avatar, FVector& OutCenter) const
{
	UWorld* World = Avatar ? Avatar->GetWorld() : nullptr;
	if (!World)
	{
		return false;
	}

	const FVector Location = Avatar->GetActorLocation();
	if (Location.ContainsNaN())
	{
		return false;
	}

	float CollisionRadius = 0.f;
	float CollisionHalfHeight = 0.f;
	Avatar->GetSimpleCollisionCylinder(CollisionRadius, CollisionHalfHeight);

	const FVector TraceStart = Location;
	const FVector TraceEnd = Location - FVector(0.f, 0.f, CollisionHalfHeight + GroundTraceDistance);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(LBMonsterStompGround), false, Avatar);
	FHitResult GroundHit;
	if (!World->LineTraceSingleByObjectType(GroundHit, TraceStart, TraceEnd, FCollisionObjectQueryParams(ECC_WorldStatic), QueryParams))
	{
		return false;
	}

	if (!GroundHit.bBlockingHit || GroundHit.ImpactPoint.ContainsNaN() || GroundHit.ImpactNormal.Z < StompMinGroundNormalZ)
	{
		return false;
	}

	OutCenter = GroundHit.ImpactPoint;
	return true;
}
