// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "GameplayTagContainer.h"
#include "LB_MonsterAIController.generated.h"

class UAbilitySystemComponent;
class UStateTree;
class UStateTreeAIComponent;
class ALB_MonsterBase;
class ALB_GameMode;
class APawn;
class ULB_AttributeSet;
struct FGameplayEffectContextHandle;

// 몬스터 전투 참여 단계. Passive(평상시) → Alert(발견 후 반응 대기) → Engaged(전투 참여)
UENUM(BlueprintType)
enum class ELB_AwarenessPhase : uint8
{
	Passive,
	Alert,
	Engaged,
};

// 최초 발견 입력 출처. Sight·Damage는 직접 발견(주변 전파), Relay는 전파 수신(재전파 없음)
UENUM(BlueprintType)
enum class ELB_AwarenessSource : uint8
{
	Sight,
	Damage,
	Relay,
};

/**
 * 근접 몬스터용 서버 AI 컨트롤러.
 * StateTree는 자동 시작하지 않고 TryStartCombatLogic()에서 조건이 모두 맞을 때 한 번만 시작한다.
 */
UCLASS()
class LB_API ALB_MonsterAIController : public AAIController
{
	GENERATED_BODY()

public:
	ALB_MonsterAIController();

	// Controller BeginPlay, 몬스터 BeginPlay/ASC ActorInfo, Authority, 생존, Tree 지정이 모두 충족되면 Logic 시작
	void TryStartCombatLogic();

	UStateTreeAIComponent* GetStateTreeAIComponent() const { return StateTreeAIComponent; }

	// 현재 전투 타깃. Engaged 단계에서 같은 방의 유효한 플레이어 Pawn일 때만 반환, 그 외 nullptr
	UFUNCTION(BlueprintPure, Category = "LB|AI")
	AActor* GetCombatTarget() const;

	// 서버 전용. nullptr은 타깃만 해제(전투 참여는 유지), 자기 자신은 무시
	// 비null은 Engaged 단계의 유효 후보 Pawn만 수락한다
	void SetCombatTarget(AActor* NewTarget);

	// 서버 전용. 인식 단계 갱신. Passive면 거리 인식, Alert면 만료 시 Engaged 승격, 무효 대상은 방 전체에서 재선정
	ELB_AwarenessPhase RefreshAwareness();

	// 서버 전용. Passive에서 최초 유효 입력만 수락. Sight·Damage는 주변 아군에게 한 번 Relay 전파
	bool TryAlert(APawn* Player, ELB_AwarenessSource Source);

	ELB_AwarenessPhase GetAwarenessPhase() const { return AwarenessPhase; }

	// Logic 시작 직전 저장한 배회 원점. 저장 전이면 현재 Pawn 위치
	FVector GetWanderOrigin() const;

	// 서버의 준비된 생존 몬스터, 활성 방, Passive 단계일 때만 true
	bool CanPatrol() const;

	// 서버 전용. World의 실행 중인 모든 몬스터 StateTree에 Event.AI.PlayerAvailable 전송
	// 타깃이 없어 NoTarget에서 대기 중인 몬스터만 이 이벤트로 재탐색한다
	static void NotifyPlayerAvailable(UWorld* World);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	UPROPERTY(VisibleAnywhere, Category = "LB|AI")
	TObjectPtr<UStateTreeAIComponent> StateTreeAIComponent;

	// BP_MonsterAIController Class Defaults에서 지정
	UPROPERTY(EditDefaultsOnly, Category = "LB|AI")
	TObjectPtr<UStateTree> CombatStateTree;

private:
	// 몬스터 초기화(BeginPlay/ASC ActorInfo)가 끝났는지
	bool IsMonsterReady(const ALB_MonsterBase* Monster) const;

	void ScheduleStartRetry();
	void OnStartRetryTick();

	// 재시도 예약, Logic, 이동 정리
	void StopCombatLogic(const FString& Reason);

	// 서버 전용. 몬스터 ASC의 State.Death NewOrRemoved 구독. 같은 ASC 중복 구독은 무시, 다른 ASC면 이전 구독 해제
	void BindDeathTagEvent(UAbilitySystemComponent* ASC);
	void UnbindDeathTagEvent();
	void OnDeathTagChanged(const FGameplayTag Tag, int32 NewCount);

	// 서버 전용. 몬스터 AttributeSet의 OnSurvivingDamage 구독. 같은 Set 중복 구독은 무시, 다른 Set이면 이전 구독 해제
	void BindSurvivingDamageEvent(ULB_AttributeSet* AttributeSet);
	void UnbindSurvivingDamageEvent();

	// 생존 피해의 원시전자를 플레이어 Pawn으로 해석해 Damage 인식 입력으로 전달. 투사체 자체는 타깃으로 삼지 않음
	void HandleSurvivingDamage(const FGameplayEffectContextHandle& Context);

	// 사망 정리. 이동 정지, Target 해제, 근접 공격 Spec 취소, Hitbox 강제 종료를 멱등 수행
	// Dead 상태 선택은 StateTree에 맡기므로 Logic은 정지하지 않음
	void HandleMonsterDeath();

	// 인식 판정 가능 조건(서버, 시작 준비 완료, 준비된 생존 몬스터, GameMode 활성 방). 충족 시 Monster 반환
	ALB_MonsterBase* GetAwareMonster(const ALB_GameMode*& OutGameMode) const;

	// 방 소속·현재 Pawn·PlayerState·Team.Player·생존을 검사
	bool IsValidAwarenessCandidate(const ALB_MonsterBase* Monster, const ALB_GameMode* GameMode, const APawn* CandidatePawn) const;

	// XY 거리² 최단 후보(동률은 낮은 PlayerId). MaxDistSq < 0이면 거리 제한 없음
	APawn* FindBestAwarenessCandidate(const ALB_MonsterBase* Monster, const ALB_GameMode* GameMode, double MaxDistSq) const;

	// 최초 발견 순간 같은 방·Level의 주변 생존 몬스터에게 한 번 Relay
	void RelayAlertToAllies(ALB_MonsterBase* Monster, const ALB_GameMode* GameMode, APawn* Player, float AllyRadius);

	// 단계, 약한 후보, 만료 시각, 타깃 초기화
	void ResetAwareness();

	// 배회 원점과 시작 준비 상태까지 초기화(교체·UnPossess·EndPlay)
	void ResetAwarenessLifecycle();

	ELB_AwarenessPhase AwarenessPhase = ELB_AwarenessPhase::Passive;

	// Alert 후보. Engaged에서는 TargetActor를 사용
	TWeakObjectPtr<APawn> AwarenessCandidate;

	// 서버 World 시간 기준 Alert 만료 시각
	double AlertExpireTime = 0.0;

	FVector WanderOrigin = FVector::ZeroVector;

	// Logic 시작 직전 true. StartLogic 내부 첫 Enter부터 인식 판정을 허용한다
	bool bAwarenessReady = false;

	// 타깃은 Controller만 소유하며 다른 객체에 복사하지 않음
	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> TargetActor;

	// 사망 태그를 구독 중인 ASC와 핸들
	TWeakObjectPtr<UAbilitySystemComponent> DeathTagBoundASC;
	FDelegateHandle DeathTagHandle;

	// 생존 피해를 구독 중인 AttributeSet과 핸들
	TWeakObjectPtr<ULB_AttributeSet> SurvivingDamageBoundSet;
	FDelegateHandle SurvivingDamageHandle;

	FTimerHandle StartRetryHandle;
	int32 StartRetryCount = 0;
	bool bCombatLogicStarted = false;

	// Pawn 초기화 대기 최대 틱 수
	static constexpr int32 MaxStartRetryCount = 30;
};
