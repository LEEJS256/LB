// LB_GA_Revive.h
#pragma once

#include "CoreMinimal.h"
#include "LB_GameplayAbility.h"
#include "LB_GA_Revive.generated.h"

class UAnimMontage;
class UGameplayEffect;

/**
 * 부활 (쓰러진 본인에게 부여). ULB_ReviveComponent가 게이지 완료 시 서버에서 Event.Revive를 보내면 발동
 * - ServerInitiated: 서버가 먼저 실행하고 소유 클라도 실행 → OwnedTags(Block.*, Invincible)가 소유 클라에도 붙어 입력 체크가 맞음
 * - 서버: 체력 회복 → State.Death 제거(GA_Death와 짝) → 부활 후 무적 GE → 몬스터 재탐색 알림
 * - 일어나는 몽타주가 끝나면 종료
 */
UCLASS()
class LB_API ULB_GA_Revive : public ULB_GameplayAbility
{
	GENERATED_BODY()

public:
	ULB_GA_Revive();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

protected:
	/** 일어나는 몽타주. 없으면 GetUpDuration 뒤에 종료 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive")
	TObjectPtr<UAnimMontage> GetUpMontage;

	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive", meta = (ClampMin = "0.0"))
	float GetUpDuration = 1.0f;

	/** 부활 시 MaxHealth 대비 회복 비율 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float ReviveHealthRatio = 0.3f;

	/** 일어난 뒤 추가 무적 (Duration GE, Granted Tags = State.Invincible). 비우면 몽타주 동안만 무적 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Revive")
	TSubclassOf<UGameplayEffect> PostReviveEffect;

private:
	void ApplyRevive_Server();

	UFUNCTION()
	void OnGetUpFinished();
};
