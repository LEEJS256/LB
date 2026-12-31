// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GAS/GA/LB_GA_MonsterAttackSkill.h"
#include "Utility/LB_DamageType.h"
#include "LB_GA_MonsterStomp.generated.h"

class AActor;
class UAbilitySystemComponent;

/**
 * 착지 충격파 전용 스킬(CryptGuardZombie). Montage·종료·쿨타임은 부모 계약을 그대로 따르고, 서버에서만 판정한다.
 * - BeginTelegraph: 지면 중심과 반경을 실행당 한 번 고정하고 GameplayCue.Monster.Stomp.Telegraph를 추가
 *   (Location = 중심, RawMagnitude = 반경). 지면을 찾지 못하면 예고·피해 없이 이번 실행을 종료한다.
 * - ApplyStompImpact: 고정된 같은 중심·반경과 HeightTolerance로 플레이어 Pawn을 한 번 조회하고,
 *   Actor 단위로 중복 제거 후 XY 중심이 원 안에 있는 대상에게만 기존 피해 경로(LBDamageUtility)로 피해를 준다.
 * - EndTelegraph: 예고 Cue를 멱등 제거. 착지·EndAbility(종료·취소) 모두에서 호출된다.
 */
UCLASS()
class LB_API ULB_GA_MonsterStomp : public ULB_GA_MonsterAttackSkill
{
	GENERATED_BODY()

public:
	// 부모 조건 + 유효한 반경·높이 설정을 요구
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	// 서버·활성 실행에서 처음 호출될 때만 중심·반경을 고정하고 예고 Cue를 추가. 성공 시 true
	// 지면을 확인할 수 없으면 이번 실행을 종료(취소)하고 false
	bool BeginTelegraph();

	// 예고가 고정된 실행에서 한 번만 질의·피해를 적용하고 예고를 제거. 이후 호출은 무시
	void ApplyStompImpact();

	// 이번 실행이 추가한 예고 Cue만 제거. 중복 호출 안전
	void EndTelegraph();

protected:
	// 충격파 반경(cm). 예고와 피해 판정이 같은 값을 사용
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Stomp", meta = (ClampMin = "1.0", Units = "cm"))
	float Radius = 300.f;

	// 지면 중심 높이와 대상 발 높이의 허용 차(cm). 다른 층·공중 대상 제외
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Stomp", meta = (ClampMin = "0.0", Units = "cm"))
	float HeightTolerance = 100.f;

	// 지면 탐색 하향 거리(cm, 발 위치 기준)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Stomp", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundTraceDistance = 200.f;

	// 충격파 피해 설정. GE가 비어 있으면 부모의 DamageEffectClass를 사용
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Stomp")
	FLB_DamageType StompDamage;

private:
	bool HasValidStompConfig() const;

	// 몬스터 발 아래 지면 위치를 서버에서 조회
	bool FindGroundCenter(const AActor* Avatar, FVector& OutCenter) const;

	// 고정된 예고 값
	FVector TelegraphCenter = FVector::ZeroVector;
	float TelegraphRadius = 0.f;

	// 이번 실행에서 예고를 고정했는지 / 착지를 처리했는지 (실행당 한 번)
	bool bTelegraphLocked = false;
	bool bImpactConsumed = false;

	// 예고 Cue를 추가한 ASC. 비어 있으면 제거할 Cue 없음
	TWeakObjectPtr<UAbilitySystemComponent> TelegraphCueASC;

	mutable bool bWarnedInvalidStomp = false;
};
