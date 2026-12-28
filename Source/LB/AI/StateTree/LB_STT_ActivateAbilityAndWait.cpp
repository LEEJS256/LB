// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/StateTree/LB_STT_ActivateAbilityAndWait.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Character/Monster/LB_MeleeMonster.h"
#include "Components/SkeletalMeshComponent.h"
#include "Controller/LB_MonsterAIController.h"
#include "GAS/Attribute/LB_AttributeSet.h"
#include "StateTreeExecutionContext.h"
#include "Utility/LB_NativeGameplayTag.h"

namespace
{
	float ResolveMeleeTimeout(const ALB_MeleeMonster& Monster, const UAbilitySystemComponent& ASC,
		const FGameplayAbilitySpec& Spec, float FallbackSeconds)
	{
		const UAnimMontage* Montage = ASC.GetCurrentMontage();
		const UAnimInstance* Anim = Monster.GetMesh() ? Monster.GetMesh()->GetAnimInstance() : nullptr;
		if (!Montage || !Anim || !ASC.GetAnimatingAbility() || ASC.GetAnimatingAbility() != Spec.GetPrimaryInstance())
		{
			return FallbackSeconds;
		}

		// 단발 공격 전체 길이를 기준으로 한다. 실제 Blend Out이나 취소는 기존 종료 이벤트로 즉시 처리한다.
		const float Rate = Anim->Montage_GetEffectivePlayRate(Montage);
		const float Length = Montage->GetPlayLength();
		if (!FMath::IsFinite(Rate) || Rate <= 0.f || !FMath::IsFinite(Length) || Length <= 0.f)
		{
			return FallbackSeconds;
		}

		constexpr float SafetyMarginSeconds = 0.5f;
		const float Timeout = Length / Rate + SafetyMarginSeconds;
		return FMath::IsFinite(Timeout) ? Timeout : FallbackSeconds;
	}
}

FLB_STT_ActivateAbilityAndWait::FLB_STT_ActivateAbilityAndWait()
{
	// Target·사망·Timeout 감시는 State가 활성인 동안의 Task Tick만 담당
	bShouldCallTick = true;
}

EStateTreeRunStatus FLB_STT_ActivateAbilityAndWait::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	Cleanup(InstanceData);

	if (!IsValidTolerance(InstanceData.AttackRange)
		|| !IsValidTolerance(InstanceData.AttackDepthTolerance)
		|| !IsValidTolerance(InstanceData.AttackHeightTolerance)
		|| !FMath::IsFinite(InstanceData.TimeoutSeconds) || InstanceData.TimeoutSeconds <= 0.f)
	{
		return EStateTreeRunStatus::Failed;
	}

	ALB_MonsterAIController* AIController = InstanceData.AIController;
	if (!IsValid(AIController) || !AIController->HasAuthority())
	{
		return EStateTreeRunStatus::Failed;
	}

	ALB_MeleeMonster* Monster = Cast<ALB_MeleeMonster>(AIController->GetPawn());
	AActor* Target = AIController->GetCombatTarget();
	if (!IsAliveMonster(Monster) || !IsAlivePlayerPawn(Target))
	{
		return EStateTreeRunStatus::Failed;
	}

	// 진입 조건 평가 이후 위치가 바뀌었을 수 있으므로 현재 위치로 다시 확인
	if (!IsInAttackRange(InstanceData, Target->GetActorLocation() - Monster->GetActorLocation()))
	{
		return EStateTreeRunStatus::Failed;
	}

	UAbilitySystemComponent* ASC = Monster->GetAbilitySystemComponent();
	if (!ASC)
	{
		return EStateTreeRunStatus::Failed;
	}

	// 지금 사용할 수 있는 전용 스킬(MonsterData 순서) 뒤에 기본공격을 붙인다. 쿨타임 중인 후보는 이미 제외되어 대기 없이 다음 후보로 넘어감
	TArray<FGameplayAbilitySpecHandle> Candidates;
	Monster->CollectAttackSkillCandidates(Target, Candidates);

	// 이미 실행 중인 기본공격 Spec의 종료를 이번 실행으로 오인하지 않도록 후보에서 제외
	const FGameplayAbilitySpecHandle MeleeHandle = Monster->FindMeleeAttackSpecHandle();
	const FGameplayAbilitySpec* MeleeSpec = ASC->FindAbilitySpecFromHandle(MeleeHandle);
	if (MeleeSpec && !MeleeSpec->IsActive())
	{
		Candidates.AddUnique(MeleeHandle);
	}

	if (Candidates.IsEmpty())
	{
		return EStateTreeRunStatus::Failed;
	}

	AIController->StopMovement();

	TSharedPtr<FLB_AbilityExecutionResult> ExecutionResult;
	FGameplayAbilitySpecHandle SpecHandle;
	bool bStarted = false;
	for (const FGameplayAbilitySpecHandle& CandidateHandle : Candidates)
	{
		// 이전 시도가 활성화 도중 이 Spec을 실행시켰을 수 있으므로 시도 직전에 다시 확인
		const FGameplayAbilitySpec* CandidateSpec = ASC->FindAbilitySpecFromHandle(CandidateHandle);
		if (!CandidateSpec || CandidateSpec->IsActive())
		{
			continue;
		}

		// 동기 종료도 수집하도록 요청 전에 구독. 시도마다 새 결과를 만들어 이전 후보의 종료가 섞이지 않게 함
		ExecutionResult = MakeShared<FLB_AbilityExecutionResult>();
		InstanceData.ExecutionResult = ExecutionResult;
		InstanceData.SpecHandle = CandidateHandle;
		InstanceData.AttackTarget = Target;
		InstanceData.ElapsedTime = 0.f;
		InstanceData.SubscribedASC = ASC;
		InstanceData.AbilityEndedHandle = ASC->OnAbilityEnded.AddStatic(&FLB_STT_ActivateAbilityAndWait::OnAbilityEnded,
			TWeakPtr<FLB_AbilityExecutionResult>(ExecutionResult), CandidateHandle);

		// 방향 확정과 활성화는 RequestAttackAbility가 한 번에 처리
		const bool bAccepted = Monster->RequestAttackAbility(Target, CandidateHandle);
		if (bAccepted || ExecutionResult->bEnded)
		{
			SpecHandle = CandidateHandle;
			bStarted = true;
			break;
		}

		// 시작되지 않은 시도. 구독과 결과를 버리고 다음 후보를 시도 (소유한 실행이 없으므로 취소하지 않음)
		Cleanup(InstanceData);
		ExecutionResult.Reset();

		// 시도 중 몬스터·타깃 상태가 바뀌었으면 더 시도하지 않음
		if (!IsAliveMonster(Monster) || AIController->GetCombatTarget() != Target || !IsAlivePlayerPawn(Target))
		{
			return EStateTreeRunStatus::Failed;
		}
	}

	if (!bStarted)
	{
		return EStateTreeRunStatus::Failed;
	}

	if (ExecutionResult->bEnded)
	{
		// 요청 안에서 이미 끝난 실행. 정상 종료와 취소 종료를 구분
		const EStateTreeRunStatus Status = ExecutionResult->bWasCancelled ? EStateTreeRunStatus::Failed : EStateTreeRunStatus::Succeeded;
		Cleanup(InstanceData);
		return Status;
	}

	// 요청은 성공했지만 실행 중이 아니면 기다릴 종료가 없음
	const FGameplayAbilitySpec* Spec = ASC->FindAbilitySpecFromHandle(SpecHandle);
	if (!Spec || !Spec->IsActive())
	{
		Cleanup(InstanceData);
		return EStateTreeRunStatus::Failed;
	}

	// 요청 성공 후 실제 재생 배속(RateScale 포함)을 한 번만 읽고 StateTree 바인딩 값은 유지한다.
	InstanceData.ExecutionTimeoutSeconds = ResolveMeleeTimeout(*Monster, *ASC, *Spec, InstanceData.TimeoutSeconds);
	InstanceData.bOwnsExecution = true;
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FLB_STT_ActivateAbilityAndWait::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!InstanceData.bOwnsExecution)
	{
		return EStateTreeRunStatus::Failed;
	}

	const EStateTreeRunStatus EndedStatus = ConsumeEndedResult(InstanceData);
	if (EndedStatus != EStateTreeRunStatus::Running)
	{
		return EndedStatus;
	}

	const ALB_MonsterAIController* AIController = InstanceData.AIController;
	const bool bControllerValid = IsValid(AIController) && AIController->HasAuthority();
	const APawn* Monster = bControllerValid ? AIController->GetPawn() : nullptr;
	const AActor* CurrentTarget = bControllerValid ? AIController->GetCombatTarget() : nullptr;

	// 공격 대상이 바뀌거나 사라졌거나, 어느 한쪽이 죽었으면 중단
	const bool bTargetLost = !CurrentTarget || CurrentTarget != InstanceData.AttackTarget.Get() || !IsAlivePlayerPawn(CurrentTarget);
	if (!bControllerValid || !IsAliveMonster(Monster) || bTargetLost || !InstanceData.SubscribedASC.IsValid())
	{
		CancelOwnExecution(InstanceData);
		return EStateTreeRunStatus::Failed;
	}

	InstanceData.ElapsedTime += DeltaTime;
	if (InstanceData.ElapsedTime >= InstanceData.ExecutionTimeoutSeconds)
	{
		CancelOwnExecution(InstanceData);
		return EStateTreeRunStatus::Failed;
	}

	return EStateTreeRunStatus::Running;
}

void FLB_STT_ActivateAbilityAndWait::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	Cleanup(Context.GetInstanceData(*this));
}

void FLB_STT_ActivateAbilityAndWait::OnAbilityEnded(const FAbilityEndedData& EndedData, TWeakPtr<FLB_AbilityExecutionResult> WeakResult, FGameplayAbilitySpecHandle SpecHandle)
{
	if (EndedData.AbilitySpecHandle != SpecHandle)
	{
		return;
	}

	// 실행이 정리된 뒤 늦게 온 종료나 같은 실행의 중복 종료는 무시
	const TSharedPtr<FLB_AbilityExecutionResult> Result = WeakResult.Pin();
	if (!Result || Result->bEnded)
	{
		return;
	}

	Result->bEnded = true;
	Result->bWasCancelled = EndedData.bWasCancelled;
}

void FLB_STT_ActivateAbilityAndWait::Unsubscribe(FInstanceDataType& InstanceData)
{
	if (UAbilitySystemComponent* ASC = InstanceData.SubscribedASC.Get())
	{
		ASC->OnAbilityEnded.Remove(InstanceData.AbilityEndedHandle);
	}
	InstanceData.AbilityEndedHandle.Reset();
}

void FLB_STT_ActivateAbilityAndWait::CancelOwnExecution(FInstanceDataType& InstanceData)
{
	if (!InstanceData.bOwnsExecution)
	{
		return;
	}

	// 취소 중 동기 종료 콜백이 와도 다시 취소하지 않도록 먼저 소유 해제
	InstanceData.bOwnsExecution = false;

	const bool bAlreadyEnded = InstanceData.ExecutionResult.IsValid() && InstanceData.ExecutionResult->bEnded;
	UAbilitySystemComponent* ASC = InstanceData.SubscribedASC.Get();
	if (!bAlreadyEnded && ASC)
	{
		ASC->CancelAbilityHandle(InstanceData.SpecHandle);
	}
}

void FLB_STT_ActivateAbilityAndWait::Cleanup(FInstanceDataType& InstanceData)
{
	// 구독을 먼저 끊어 취소로 인한 종료가 결과에 다시 기록되지 않게 함
	Unsubscribe(InstanceData);
	CancelOwnExecution(InstanceData);

	InstanceData.ExecutionResult.Reset();
	InstanceData.SubscribedASC.Reset();
	InstanceData.SpecHandle = FGameplayAbilitySpecHandle();
	InstanceData.AttackTarget.Reset();
	InstanceData.ElapsedTime = 0.f;
	InstanceData.ExecutionTimeoutSeconds = 0.f;
}

EStateTreeRunStatus FLB_STT_ActivateAbilityAndWait::ConsumeEndedResult(FInstanceDataType& InstanceData)
{
	const FLB_AbilityExecutionResult* Result = InstanceData.ExecutionResult.Get();
	if (!Result || !Result->bEnded)
	{
		return EStateTreeRunStatus::Running;
	}

	// 이미 끝난 실행이므로 이후 정리에서 취소하지 않음
	InstanceData.bOwnsExecution = false;
	return Result->bWasCancelled ? EStateTreeRunStatus::Failed : EStateTreeRunStatus::Succeeded;
}

bool FLB_STT_ActivateAbilityAndWait::IsValidTolerance(float Value)
{
	return FMath::IsFinite(Value) && Value >= 0.f;
}

bool FLB_STT_ActivateAbilityAndWait::IsInAttackRange(const FInstanceDataType& InstanceData, const FVector& Delta)
{
	return FMath::Abs(Delta.X) <= InstanceData.AttackRange
		&& FMath::Abs(Delta.Y) <= InstanceData.AttackDepthTolerance
		&& FMath::Abs(Delta.Z) <= InstanceData.AttackHeightTolerance;
}

bool FLB_STT_ActivateAbilityAndWait::IsAliveMonster(const APawn* Pawn)
{
	const ALB_MonsterBase* Monster = Cast<ALB_MonsterBase>(Pawn);
	if (!IsValid(Monster) || Monster->IsDead())
	{
		return false;
	}

	const UAbilitySystemComponent* ASC = Monster->GetAbilitySystemComponent();
	return ASC && ASC->HasMatchingGameplayTag(TAG_Team_Monster) && !ASC->HasMatchingGameplayTag(TAG_State_Death);
}

bool FLB_STT_ActivateAbilityAndWait::IsAlivePlayerPawn(const AActor* Actor)
{
	const APawn* Pawn = Cast<APawn>(Actor);
	if (!IsValid(Pawn) || !Pawn->IsPlayerControlled())
	{
		return false;
	}

	const UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Pawn);
	if (!ASC || !ASC->HasMatchingGameplayTag(TAG_Team_Player) || ASC->HasMatchingGameplayTag(TAG_State_Death))
	{
		return false;
	}

	if (!ASC->HasAttributeSetForAttribute(ULB_AttributeSet::GetHealthAttribute()))
	{
		return false;
	}

	return ASC->GetNumericAttribute(ULB_AttributeSet::GetHealthAttribute()) > 0.f;
}
