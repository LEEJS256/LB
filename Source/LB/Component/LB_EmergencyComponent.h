// LB_EmergencyComponent.h
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LB_EmergencyComponent.generated.h"

class ALB_PlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLB_OnDownedCountChanged, int32, DownedCount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLB_OnEmergencyDepleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLB_OnPartyWiped);

/**
 * 파티 공유 EMERGENCY 게이지. GameState(BP_GameState)에 붙인다.
 * - 서버만 값을 바꾸고 클라는 복제값 + DrainPerSecond로 보간해서 표시한다
 * - 쓰러진(State.Death) 인원 수에 따라 초당 감소량이 커진다 (DrainPerSecondByDownedCount)
 * - 0이 되면 쓰러져 있던 플레이어는 부활 불가(ReviveLocked)가 되고 OnEmergencyDepleted를 알린다 (게임오버 처리는 GameMode 몫)
 */
UCLASS(ClassGroup = (LB), meta = (BlueprintSpawnableComponent))
class LB_API ULB_EmergencyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULB_EmergencyComponent();

	/** 월드의 GameState에서 찾는다. 없으면 nullptr */
	static ULB_EmergencyComponent* Get(const UObject* WorldContextObject);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// ---- 조회 (서버/클라) ----
	UFUNCTION(BlueprintPure, Category = "LB|Revive")
	float GetEmergency() const { return Emergency; }

	UFUNCTION(BlueprintPure, Category = "LB|Revive")
	float GetMaxEmergency() const { return MaxEmergency; }

	/** UI용. 마지막 복제값에서 DrainPerSecond만큼 흘러간 값을 0~1로 돌려준다 (클라 보간) */
	UFUNCTION(BlueprintPure, Category = "LB|Revive")
	float GetPredictedEmergencyRatio() const;

	UFUNCTION(BlueprintPure, Category = "LB|Revive")
	int32 GetDownedCount() const { return DownedCount; }

	UFUNCTION(BlueprintPure, Category = "LB|Revive")
	float GetDrainPerSecond() const { return DrainPerSecond; }

	UFUNCTION(BlueprintPure, Category = "LB|Revive")
	bool IsDepleted() const { return bDepleted; }

	// ---- 서버 전용 ----
	/** 게이지 회복/감소 (방 클리어 보상 등). 음수면 감소 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "LB|Revive")
	void AddEmergency(float Amount);

	/** 게이지를 가득 채우고 고갈 상태를 푼다 (재도전/체크포인트) */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "LB|Revive")
	void ResetEmergency();

	/** 누가 쓰러지거나 일어났을 때 ULB_ReviveComponent가 호출 → 즉시 재계산 */
	void NotifyDownedChanged();

	// ---- Delegates ----
	UPROPERTY(BlueprintAssignable, Category = "LB|Revive")
	FLB_OnDownedCountChanged OnDownedCountChanged;

	/** 게이지 0 도달 (서버/클라 모두 호출) */
	UPROPERTY(BlueprintAssignable, Category = "LB|Revive")
	FLB_OnEmergencyDepleted OnEmergencyDepleted;

	/** 살아있는 플레이어가 0명 (서버 전용) */
	UPROPERTY(BlueprintAssignable, Category = "LB|Revive")
	FLB_OnPartyWiped OnPartyWiped;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// ---- 설정 ----
	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive", meta = (ClampMin = "1.0"))
	float MaxEmergency = 100.f;

	/**
	 * 쓰러진 인원 수별 초당 감소량. 인덱스 = 쓰러진 인원 수
	 * 예) {0, 2, 5, 10} → 1명 2/s, 2명 5/s, 3명 10/s. 배열보다 많으면 마지막 값 사용
	 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive")
	TArray<float> DrainPerSecondByDownedCount = { 0.f, 2.f, 5.f, 10.f };

	/** 아무도 쓰러져 있지 않을 때 초당 회복량. 0이면 회복 없음 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive", meta = (ClampMin = "0.0"))
	float RegenPerSecond = 0.f;

	/** 전원이 쓰러지면 게이지와 상관없이 OnPartyWiped */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive")
	bool bWipeWhenAllDowned = true;

	/** 서버 갱신 주기(초) */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive", meta = (ClampMin = "0.02"))
	float UpdateInterval = 0.1f;

private:
	void ServerUpdate();
	void RecountDowned(int32& OutDowned, int32& OutTotal) const;
	float GetDrainForCount(int32 Count) const;
	void HandleDepleted();

	UFUNCTION()
	void OnRep_DownedCount();

	UFUNCTION()
	void OnRep_Depleted();

	UPROPERTY(Replicated)
	float Emergency = 100.f;

	/** 양수 = 감소, 음수 = 회복. 클라 보간용 */
	UPROPERTY(Replicated)
	float DrainPerSecond = 0.f;

	/** Emergency를 마지막으로 갱신한 서버 시간 (GetServerWorldTimeSeconds 기준) */
	UPROPERTY(Replicated)
	double EmergencyServerTime = 0.0;

	UPROPERTY(ReplicatedUsing = OnRep_DownedCount)
	int32 DownedCount = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Depleted)
	bool bDepleted = false;

	bool bWiped = false;
	double LastUpdateTime = 0.0;
	FTimerHandle UpdateTimer;
};
