// LB_ReviveComponent.h
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "LB_ReviveComponent.generated.h"

class APlayerState;
class ALB_PlayerState;
class UAbilitySystemComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLB_OnReviveProgressChanged, float, Progress, int32, HelperCount);

/**
 * 플레이어 1명의 부활 게이지. PlayerState(BP_PlayerState)에 붙인다.
 * - 쓰러짐 = ASC의 State.Death (GA_Death가 붙임). 별도 bool을 두지 않는다
 * - 쓰러진 본인이 연타 → ServerMashSelf, 근처 살아있는 아군이 연타 → ServerMashAssist(대상)
 * - 서버가 진행도를 올리고(연타 간격 제한), 연타가 멈추면 서서히 깎는다
 * - 1.0 도달 → 본인 ASC에 Event.Revive → ULB_GA_Revive
 * PlayerState는 소유 클라 연결이 있으므로 이 컴포넌트의 Server RPC를 그대로 쓸 수 있다
 */
UCLASS(ClassGroup = (LB), meta = (BlueprintSpawnableComponent))
class LB_API ULB_ReviveComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULB_ReviveComponent();

	static ULB_ReviveComponent* FindForPlayerState(const APlayerState* PS);
	/** Pawn 또는 PlayerState에서 찾는다 */
	static ULB_ReviveComponent* FindForActor(const AActor* Actor);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// ---- 로컬 입력 진입점 (PlayerController가 부활 키 Started마다 호출) ----
	void HandleReviveInput();

	// ---- 조회 ----
	UFUNCTION(BlueprintPure, Category = "LB|Revive")
	bool IsDowned() const;

	UFUNCTION(BlueprintPure, Category = "LB|Revive")
	float GetReviveProgress() const { return ReviveProgress; }

	/** 지금 연타로 돕고 있는 아군 수 */
	UFUNCTION(BlueprintPure, Category = "LB|Revive")
	int32 GetHelperCount() const { return HelperCount; }

	UFUNCTION(BlueprintPure, Category = "LB|Revive")
	bool IsReviveLocked() const { return bReviveLocked; }

	/** 반경 안에서 가장 가까운, 부활 가능한 쓰러진 아군 (자기 자신 제외) */
	ALB_PlayerState* FindAssistTarget() const;

	/** 이 PlayerState의 Pawn이 Target 곁(AssistRadius * Tolerance 안)에 있는지 */
	bool IsInAssistRange(const ALB_PlayerState* Target, float Tolerance = 1.f) const;

	ALB_PlayerState* GetAssistTarget() const { return AssistTarget.Get(); }
	void SetAssistTarget(ALB_PlayerState* Target);
	void ClearAssistTarget() { AssistTarget.Reset(); }

	/** 이 머신에서 마지막으로 돕기 연타를 한 시간 (GA_ReviveAssist 유휴 종료 판정) */
	double GetLastAssistMashTime() const { return LastAssistMashTime; }

	float GetAssistRadius() const { return AssistRadius; }

	// ---- 서버 전용 ----
	void SetReviveLocked(bool bLocked);

	UPROPERTY(BlueprintAssignable, Category = "LB|Revive")
	FLB_OnReviveProgressChanged OnReviveProgressChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// ---- 설정 ----
	/** 쓰러진 본인 연타 1회당 증가량 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive", meta = (ClampMin = "0.0"))
	float SelfMashAmount = 0.025f;

	/** 곁에 있는 아군 연타 1회당 증가량 (여러 명이면 각자 더해짐) */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive", meta = (ClampMin = "0.0"))
	float AssistMashAmount = 0.06f;

	/** 연타가 멈췄을 때 초당 감소량 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive", meta = (ClampMin = "0.0"))
	float DecayPerSecond = 0.08f;

	/** 마지막 연타 후 이 시간(초)이 지나야 감소 시작 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive", meta = (ClampMin = "0.0"))
	float DecayDelay = 0.35f;

	/** 서버가 받아주는 최소 연타 간격(초). 매크로/중복 입력 방지 (0.06 = 초당 약 16회) */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive", meta = (ClampMin = "0.0"))
	float MinMashInterval = 0.06f;

	/** 부활 돕기 가능 거리 (XY 평면) */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive", meta = (ClampMin = "0.0"))
	float AssistRadius = 250.f;

	/** 이 시간(초) 안에 연타한 아군만 HelperCount에 센다 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive", meta = (ClampMin = "0.0"))
	float HelperActiveWindow = 0.6f;

	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive", meta = (ClampMin = "0.02"))
	float UpdateInterval = 0.1f;

private:
	UAbilitySystemComponent* GetASC() const;
	ALB_PlayerState* GetOwnerPS() const;

	void OnDeathTagChanged(const FGameplayTag Tag, int32 NewCount);

	UFUNCTION(Server, Reliable)
	void ServerMashSelf();

	UFUNCTION(Server, Reliable)
	void ServerMashAssist(ALB_PlayerState* Target);

	/** 서버: 진행도 추가. Helper가 nullptr이면 본인 연타 */
	void AddProgress_Server(float Amount, ALB_PlayerState* Helper);
	void ServerDecayTick();
	void TriggerRevive_Server();
	void ResetProgress_Server();

	UFUNCTION()
	void OnRep_ReviveProgress();

	UPROPERTY(ReplicatedUsing = OnRep_ReviveProgress)
	float ReviveProgress = 0.f;

	UPROPERTY(ReplicatedUsing = OnRep_ReviveProgress)
	int32 HelperCount = 0;

	UPROPERTY(Replicated)
	bool bReviveLocked = false;

	// 서버 상태
	double LastSelfMashTime = -1000.0;
	double LastAnyMashTime = -1000.0;
	double LastDecayTime = 0.0;
	TMap<TWeakObjectPtr<ALB_PlayerState>, double> HelperLastMashTime;
	bool bReviveTriggered = false;
	FTimerHandle DecayTimer;

	// 각 머신 로컬 상태 (GA_ReviveAssist가 사용)
	TWeakObjectPtr<ALB_PlayerState> AssistTarget;
	double LastAssistMashTime = -1000.0;

	FDelegateHandle DeathTagHandle;
};
