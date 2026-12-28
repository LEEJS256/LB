// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/StateTree/LB_STT_FindTarget.h"

#include "Character/Monster/LB_MonsterBase.h"
#include "Controller/LB_MonsterAIController.h"
#include "Data/LB_MonsterDataAsset.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "StateTreeAsyncExecutionContext.h"
#include "StateTreeExecutionContext.h"
#include "TimerManager.h"

FLB_STT_FindTarget::FLB_STT_FindTarget()
{
	// 평가는 반복 타이머가 담당
	bShouldCallTick = false;
}

EStateTreeRunStatus FLB_STT_FindTarget::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

	// 재진입마다 이전 타이머·소유 이동을 정리하고 Idle과 Output을 초기화
	Cleanup(InstanceData);
	InstanceData.TargetActor = nullptr;
	InstanceData.WanderPhase = ELB_FindTargetWanderPhase::None;
	InstanceData.IdleEndTime = 0.0;
	InstanceData.MoveStartTime = 0.0;

	const EStateTreeRunStatus FirstStatus = UpdateSearch(InstanceData);
	if (FirstStatus != EStateTreeRunStatus::Running)
	{
		Cleanup(InstanceData);
		return FirstStatus;
	}

	ALB_MonsterAIController* AIController = InstanceData.AIController;
	UWorld* World = IsValid(AIController) ? AIController->GetWorld() : nullptr;
	if (!World)
	{
		Cleanup(InstanceData);
		return EStateTreeRunStatus::Failed;
	}

	// 약한 실행 컨텍스트만 캡처. Pawn·InstanceData raw 참조는 보관하지 않음
	World->GetTimerManager().SetTimer(InstanceData.UpdateTimerHandle,
		FTimerDelegate::CreateLambda([WeakContext = Context.MakeWeakExecutionContext()]()
		{
			const FStateTreeStrongExecutionContext StrongContext = WeakContext.MakeStrongExecutionContext();
			FInstanceDataType* Data = StrongContext.GetInstanceDataPtr<FInstanceDataType>();
			if (!Data)
			{
				return;
			}

			const EStateTreeRunStatus Status = UpdateSearch(*Data);
			if (Status == EStateTreeRunStatus::Running)
			{
				return;
			}

			// 완료 전 타이머·소유 이동 정리. Output은 유지
			Cleanup(*Data);
			StrongContext.FinishTask(Status == EStateTreeRunStatus::Succeeded
				? EStateTreeFinishTaskType::Succeeded
				: EStateTreeFinishTaskType::Failed);
		}),
		UpdateInterval, true);

	return EStateTreeRunStatus::Running;
}

void FLB_STT_FindTarget::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	Cleanup(Context.GetInstanceData(*this));
}

EStateTreeRunStatus FLB_STT_FindTarget::UpdateSearch(FInstanceDataType& Data)
{
	ALB_MonsterAIController* AIController = Data.AIController;
	if (!IsValid(AIController) || !AIController->HasAuthority())
	{
		Data.TargetActor = nullptr;
		return EStateTreeRunStatus::Failed;
	}

	const ALB_MonsterBase* Monster = Cast<ALB_MonsterBase>(AIController->GetPawn());
	const UWorld* World = AIController->GetWorld();
	if (!IsValid(Monster) || Monster->IsDead() || !World)
	{
		ResetWander(Data);
		Data.TargetActor = nullptr;
		return EStateTreeRunStatus::Failed;
	}

	// 이동·대기 중에도 매 평가에서 인식을 먼저 갱신
	const ELB_AwarenessPhase Phase = AIController->RefreshAwareness();

	if (Phase == ELB_AwarenessPhase::Engaged)
	{
		if (AActor* Target = AIController->GetCombatTarget())
		{
			Data.TargetActor = Target;
			return EStateTreeRunStatus::Succeeded;
		}

		// 대상 없는 전투 참여는 실패 전이 없이 정지 대기
		Data.TargetActor = nullptr;
		ResetWander(Data);
		return EStateTreeRunStatus::Running;
	}

	// Alert·Passive에서는 Chase·Attack에 타깃을 노출하지 않음
	Data.TargetActor = nullptr;

	if (Phase == ELB_AwarenessPhase::Alert || !AIController->CanPatrol())
	{
		// 발견 반응 대기 또는 방 대기. 자기 배회만 중단하고 다음 Passive 진입 시 Idle 재추첨
		ResetWander(Data);
		return EStateTreeRunStatus::Running;
	}

	UpdateWander(Data, *AIController, *Monster, *World);
	return EStateTreeRunStatus::Running;
}

void FLB_STT_FindTarget::UpdateWander(FInstanceDataType& Data, ALB_MonsterAIController& AIController, const ALB_MonsterBase& Monster, const UWorld& World)
{
	const double Now = World.GetTimeSeconds();
	const FLB_MonsterAwarenessSettings Settings = Monster.GetAwarenessSettings();

	if (Data.WanderPhase == ELB_FindTargetWanderPhase::Moving)
	{
		// 활성 요청 ID와 상태로 진행 여부 확인. 도착·실패·교체면 소유가 끝난 것
		const bool bStillOwned = Data.MoveRequestId.IsValid()
			&& AIController.GetCurrentMoveRequestID() == Data.MoveRequestId
			&& AIController.GetMoveStatus() != EPathFollowingStatus::Idle;

		if (bStillOwned && Now - Data.MoveStartTime < MaxWanderMoveTime)
		{
			return;
		}

		// 시간 초과면 자기 요청만 중단
		ResetWander(Data);
		EnterIdle(Data, Settings, Now);
		return;
	}

	if (Data.WanderPhase == ELB_FindTargetWanderPhase::None)
	{
		EnterIdle(Data, Settings, Now);
	}

	if (Now < Data.IdleEndTime)
	{
		return;
	}

	// 한 평가에 한 번만 시도. 실패하면 Idle을 다시 추첨해 다음 평가 이후로 미룸
	if (!TryStartWander(Data, AIController, Monster, World, Settings, Now))
	{
		EnterIdle(Data, Settings, Now);
	}
}

bool FLB_STT_FindTarget::TryStartWander(FInstanceDataType& Data, ALB_MonsterAIController& AIController, const ALB_MonsterBase& Monster,
	const UWorld& World, const FLB_MonsterAwarenessSettings& Settings, double Now)
{
	// 반경 0이면 배회하지 않고 제자리 대기
	const float Radius = Settings.WanderRadius;
	if (Radius <= 0.f)
	{
		return false;
	}

	// 다른 진행 중 이동 요청은 중단하지 않음
	if (AIController.GetMoveStatus() != EPathFollowingStatus::Idle)
	{
		return false;
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(const_cast<UWorld*>(&World));
	if (!NavSys)
	{
		return false;
	}

	// 원점은 Controller가 Logic 시작 전에 고정한 값이므로 배회가 누적 이동하지 않음
	const FVector Origin = AIController.GetWanderOrigin();
	ANavigationData* NavData = NavSys->GetNavDataForProps(Monster.GetNavAgentPropertiesRef(), Monster.GetNavAgentLocation());

	FNavLocation Point;
	if (!NavSys->GetRandomReachablePointInRadius(Origin, Radius, Point, NavData))
	{
		return false;
	}

	if (FVector::DistSquared2D(Origin, Point.Location) > FMath::Square(static_cast<double>(Radius)))
	{
		return false;
	}

	// 현재 위치에서 완전한 경로가 있는지 확인. 부분 경로는 거부
	const UNavigationPath* Path = NavSys->FindPathToLocationSynchronously(const_cast<UWorld*>(&World),
		Monster.GetActorLocation(), Point.Location, const_cast<ALB_MonsterBase*>(&Monster));
	if (!Path || !Path->IsValid() || Path->IsPartial())
	{
		return false;
	}

	const EPathFollowingRequestResult::Type Result = AIController.MoveToLocation(
		Point.Location, -1.f, true, true, false, false, nullptr, false);
	if (Result != EPathFollowingRequestResult::RequestSuccessful)
	{
		return false;
	}

	const FAIRequestID RequestId = AIController.GetCurrentMoveRequestID();
	if (!RequestId.IsValid())
	{
		return false;
	}

	Data.MoveRequestId = RequestId;
	Data.MoveStartTime = Now;
	Data.WanderPhase = ELB_FindTargetWanderPhase::Moving;
	return true;
}

void FLB_STT_FindTarget::EnterIdle(FInstanceDataType& Data, const FLB_MonsterAwarenessSettings& Settings, double Now)
{
	const float MinDuration = FMath::Max(0.f, FMath::Min(Settings.IdleDuration.X, Settings.IdleDuration.Y));
	const float MaxDuration = FMath::Max(0.f, FMath::Max(Settings.IdleDuration.X, Settings.IdleDuration.Y));

	Data.WanderPhase = ELB_FindTargetWanderPhase::Idle;
	Data.MoveRequestId = FAIRequestID::InvalidRequest;
	Data.IdleEndTime = Now + FMath::FRandRange(MinDuration, MaxDuration);
}

void FLB_STT_FindTarget::ResetWander(FInstanceDataType& Data)
{
	ALB_MonsterAIController* AIController = Data.AIController;
	if (Data.WanderPhase == ELB_FindTargetWanderPhase::Moving && Data.MoveRequestId.IsValid() && IsValid(AIController)
		&& AIController->GetCurrentMoveRequestID() == Data.MoveRequestId
		&& AIController->GetMoveStatus() != EPathFollowingStatus::Idle)
	{
		AIController->StopMovement();
	}

	Data.MoveRequestId = FAIRequestID::InvalidRequest;
	Data.WanderPhase = ELB_FindTargetWanderPhase::None;
}

void FLB_STT_FindTarget::Cleanup(FInstanceDataType& Data)
{
	ALB_MonsterAIController* AIController = Data.AIController;
	if (IsValid(AIController))
	{
		if (UWorld* World = AIController->GetWorld())
		{
			World->GetTimerManager().ClearTimer(Data.UpdateTimerHandle);
		}
	}
	Data.UpdateTimerHandle.Invalidate();

	ResetWander(Data);
}
