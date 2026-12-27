// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AITypes.h"
#include "StateTreeTaskBase.h"
#include "LB_STT_FindTarget.generated.h"

class ALB_MonsterAIController;
class ALB_MonsterBase;
struct FLB_MonsterAwarenessSettings;

// 평상시 행동 단계. None은 다음 평상시 평가에서 Idle로 진입(대기 시간 추첨)
UENUM()
enum class ELB_FindTargetWanderPhase : uint8
{
	None,
	Idle,
	Moving,
};

USTRUCT()
struct FLB_STT_FindTargetInstanceData
{
	GENERATED_BODY()

	// 서버 몬스터 AIController (Context 바인딩)
	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<ALB_MonsterAIController> AIController = nullptr;

	// Engaged 단계의 유효 타깃만 노출. Controller의 GetCombatTarget과 같은 값이며 그 외에는 nullptr
	UPROPERTY(EditAnywhere, Category = "Output")
	TObjectPtr<AActor> TargetActor = nullptr;

	FTimerHandle UpdateTimerHandle;

	// 이 Task가 소유한 배회 이동 요청 ID. WanderPhase == Moving일 때만 유효
	FAIRequestID MoveRequestId;

	// 서버 World 시간 기준 Idle 만료 시각과 배회 이동 시작 시각
	double IdleEndTime = 0.0;
	double MoveStartTime = 0.0;

	ELB_FindTargetWanderPhase WanderPhase = ELB_FindTargetWanderPhase::None;
};

/**
 * 서버 몬스터의 인식 단계를 0.15초 타이머로 평가한다.
 * Passive면 대기·배회, Alert면 정지 대기, Engaged이며 유효 타깃이 있으면 Output을 채우고 Succeeded.
 * 타깃 없는 대기는 Running을 유지하며 소유자 무효·사망만 Failed
 */
USTRUCT(meta = (DisplayName = "LB Find Target"))
struct LB_API FLB_STT_FindTarget : public FStateTreeTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FLB_STT_FindTargetInstanceData;

	FLB_STT_FindTarget();

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

private:
	// 인식 갱신 후 단계별 처리. Running이 아니면 Task 종료
	static EStateTreeRunStatus UpdateSearch(FInstanceDataType& Data);

	// Passive이며 CanPatrol일 때 대기·배회 진행. 한 평가에 배회 시도는 최대 한 번
	static void UpdateWander(FInstanceDataType& Data, ALB_MonsterAIController& AIController, const ALB_MonsterBase& Monster, const UWorld& World);

	// 배회 원점 반경 안 도달 가능점으로 이동 요청. 성공 시 Moving으로 전환
	static bool TryStartWander(FInstanceDataType& Data, ALB_MonsterAIController& AIController, const ALB_MonsterBase& Monster,
		const UWorld& World, const FLB_MonsterAwarenessSettings& Settings, double Now);

	// Idle 진입. IdleDuration 구간에서 대기 시간을 한 번 추첨
	static void EnterIdle(FInstanceDataType& Data, const FLB_MonsterAwarenessSettings& Settings, double Now);

	// 이 Task가 소유한 활성 이동 요청만 중단하고 배회 단계를 None으로 되돌림
	static void ResetWander(FInstanceDataType& Data);

	// 타이머와 소유 이동만 정리. Controller의 전투 참여·타깃은 건드리지 않음
	static void Cleanup(FInstanceDataType& Data);

	static constexpr float UpdateInterval = 0.15f;
	static constexpr double MaxWanderMoveTime = 5.0;
};
