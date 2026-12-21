// LB_GA_ReviveAssist.h
#pragma once

#include "CoreMinimal.h"
#include "LB_GameplayAbility.h"
#include "LB_GA_ReviveAssist.generated.h"

class UAnimMontage;
class ULB_ReviveComponent;

/**
 * 쓰러진 아군 곁에서 부활 돕기 (살아있는 플레이어에게 부여)
 * - 부활 키 첫 입력에서 발동, 이후 입력은 ULB_ReviveComponent::HandleReviveInput이 ServerMashAssist로 보냄
 * - 돕는 동안 State.Action.Revive + 이동/점프 차단 (태그는 OwnedTags로만)
 * - 대상이 일어남/부활 불가/멀어짐, 연타가 IdleTimeout 이상 끊김, 피격/사망 → 종료
 */
UCLASS()
class LB_API ULB_GA_ReviveAssist : public ULB_GameplayAbility
{
	GENERATED_BODY()

public:
	ULB_GA_ReviveAssist();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr,
		const FGameplayTagContainer* TargetTags = nullptr,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	/** 돕는 모션 (루프 섹션 권장). 비워도 동작 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive")
	TObjectPtr<UAnimMontage> AssistMontage;

	/** 마지막 연타 후 이 시간(초) 동안 입력이 없으면 돕기 종료 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive", meta = (ClampMin = "0.1"))
	float IdleTimeout = 1.0f;

	/** 대상과 거리 체크 여유 배율 (AssistRadius * 이 값을 넘으면 종료) */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive", meta = (ClampMin = "1.0"))
	float RangeTolerance = 1.1f;

	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive", meta = (ClampMin = "0.02"))
	float CheckInterval = 0.1f;

private:
	ULB_ReviveComponent* GetMyReviveComponent() const;
	void CheckContinue();
	void FaceTarget() const;

	UFUNCTION()
	void OnHitTagAdded();

	FTimerHandle CheckTimer;
};
