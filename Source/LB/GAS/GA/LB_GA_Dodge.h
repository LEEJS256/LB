// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GAS/GA/LB_GameplayAbility.h"
#include "LB_GA_Dodge.generated.h"

class ACharacter;
class UAnimMontage;
class UAbilityTask_ApplyRootMotionMoveToForce;

UENUM()
enum class ELB_DodgeType : uint8
{
	StepForward,
	StepBackward,
	RollForward,
	RollBackward
};

USTRUCT()
struct FLB_DodgeMotion
{
	GENERATED_BODY()

	// DodgeMontage 안의 섹션 이름
	UPROPERTY(EditDefaultsOnly)
	FName Section = NAME_None;

	// DashDistance / DashDuration 어트리뷰트에 곱하는 배율
	UPROPERTY(EditDefaultsOnly)
	float DistanceScale = 1.f;

	UPROPERTY(EditDefaultsOnly)
	float DurationScale = 1.f;
};

/**
 * 
 */
UCLASS()
class LB_API ULB_GA_Dodge : public ULB_GameplayAbility
{
	GENERATED_BODY()

public:
	ULB_GA_Dodge();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	                             const FGameplayAbilityActorInfo* ActorInfo,
	                             const FGameplayAbilityActivationInfo ActivationInfo,
	                             const FGameplayEventData* TriggerEventData) override;


	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle,
	                        const FGameplayAbilityActorInfo* ActorInfo,
	                        const FGameplayAbilityActivationInfo ActivationInfo,
	                        bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	UPROPERTY(EditDefaultsOnly, Category="Dodge")
	float FallbackDashDistance = 200.f;
	UPROPERTY(EditDefaultsOnly, Category="Dodge")
	float FallbackDashDuration = 0.3f;

	UPROPERTY(EditDefaultsOnly, Category = "Dodge")
	TObjectPtr<UAnimMontage> DodgeMontage;

	UPROPERTY(EditDefaultsOnly, Category="Dodge")
	FLB_DodgeMotion StepForwardMotion;
	UPROPERTY(EditDefaultsOnly, Category="Dodge")
	FLB_DodgeMotion StepBackwardMotion;
	UPROPERTY(EditDefaultsOnly, Category="Dodge")
	FLB_DodgeMotion RollForwardMotion;
	UPROPERTY(EditDefaultsOnly, Category="Dodge")
	FLB_DodgeMotion RollBackwardMotion;

	// 입력 방향 · 바라보는 방향이 이 값보다 크면 "앞" (그 외/무입력은 기본 뒤)
	UPROPERTY(EditDefaultsOnly, Category="Dodge")
	float ForwardInputThreshold = 0.3f;
	
	// Event.Ability.End
	UPROPERTY(EditDefaultsOnly, Category = "Dodge")
	FGameplayTag EndEventTag;

	UFUNCTION()
	void OnMontageFinished();

	UFUNCTION()
	void OnEndEvent(FGameplayEventData Payload);
	// 스텝 중 재입력 (컨트롤러가 AbilitySpecInputPressed + InvokeReplicatedEvent로 전달, 서버까지 복제됨)
	UFUNCTION()
	void OnDodgeInputPressed(float TimeWaited);

private:
	const FLB_DodgeMotion& GetMotion(ELB_DodgeType Type) const;
	float GetMotionDuration(const FLB_DodgeMotion& Motion) const;

	// 월드 X가 화면 좌우이므로 CurrentFacing 기준 (Right:+X / Left:-X)
	FVector GetFacingVector(const ACharacter* Character) const;

	// 입력은 클라/서버 모두 값이 있는 CMC 가속도로 판단
	FVector GetInputDirection(const ACharacter* Character) const;
	bool IsHoldingForward(const ACharacter* Character) const;

	void StartMove(ACharacter* Character, const FLB_DodgeMotion& Motion, bool bBackward);

	static bool IsStep(ELB_DodgeType Type)
	{
		return Type == ELB_DodgeType::StepForward || Type == ELB_DodgeType::StepBackward;
	}

	ELB_DodgeType CurrentDodgeType = ELB_DodgeType::StepBackward;

	// 활성화 시점에 캐싱한 어트리뷰트 값
	float CachedDashDistance = 0.f;
	float CachedDashDuration = 0.f;

	UPROPERTY()
	TObjectPtr<UAbilityTask_ApplyRootMotionMoveToForce> MoveTask;
	
};
