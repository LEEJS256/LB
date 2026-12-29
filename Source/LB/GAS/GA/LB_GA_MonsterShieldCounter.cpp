// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/GA/LB_GA_MonsterShieldCounter.h"

#include "AbilitySystemComponent.h"
#include "Character/Monster/LB_MeleeMonster.h"
#include "GameplayEffect.h"
#include "LB.h"
#include "Utility/LB_NativeGameplayTag.h"

namespace
{
	// 이 거리(cm) 미만으로 XY가 겹치면 방향을 정할 수 없으므로 방어하지 않음
	constexpr float GuardMinPlanarDistance = 1.f;
}

bool ULB_GA_MonsterShieldCounter::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	if (!HasValidGuardConfig())
	{
		if (!bWarnedInvalidGuard)
		{
			bWarnedInvalidGuard = true;
			UE_LOG(LogLB, Warning, TEXT("%s: GuardEffectClass must be an Infinite GE granting State.Monster.Guarding."), *GetName());
		}
		return false;
	}

	return true;
}

void ULB_GA_MonsterShieldCounter::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	// 이전 실행 상태는 EndAbility에서 정리되지만, 새 실행 기준으로 한 번 더 초기화
	EndGuardWindow();
	bGuardWindowConsumed = false;

	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void ULB_GA_MonsterShieldCounter::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// 취소·사망·Montage 중단 등 NotifyEnd 없이 끝나는 경로에서도 이번 실행의 방어 GE만 제거
	EndGuardWindow();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

bool ULB_GA_MonsterShieldCounter::BeginGuardWindow()
{
	if (!IsActive() || bGuardWindowConsumed || GuardEffectHandle.IsValid())
	{
		return false;
	}

	const FGameplayAbilityActorInfo* ActorInfo = GetCurrentActorInfo();
	if (!ActorInfo || !ActorInfo->IsNetAuthority() || !HasValidGuardConfig())
	{
		return false;
	}

	UAbilitySystemComponent* ASC = ActorInfo->AbilitySystemComponent.Get();
	const ALB_MeleeMonster* MeleeMonster = Cast<ALB_MeleeMonster>(ActorInfo->AvatarActor.Get());
	if (!ASC || !MeleeMonster || MeleeMonster->IsDead() || ASC->HasMatchingGameplayTag(TAG_State_Death))
	{
		return false;
	}

	// 실패해도 같은 실행에서 재시도하지 않음(실행당 한 번)
	bGuardWindowConsumed = true;

	const FActiveGameplayEffectHandle NewHandle = ApplyGameplayEffectToOwner(CurrentSpecHandle, ActorInfo, CurrentActivationInfo,
		GuardEffectClass->GetDefaultObject<UGameplayEffect>(), GetAbilityLevel());
	if (!NewHandle.IsValid())
	{
		UE_LOG(LogLB, Warning, TEXT("%s: Failed to apply guard effect."), *GetName());
		return false;
	}

	GuardEffectHandle = NewHandle;
	GuardEffectASC = ASC;
	return true;
}

void ULB_GA_MonsterShieldCounter::EndGuardWindow()
{
	if (!GuardEffectHandle.IsValid())
	{
		GuardEffectASC.Reset();
		return;
	}

	// 핸들과 ASC를 먼저 비워 재진입·중복 호출에도 한 번만 제거
	const FActiveGameplayEffectHandle HandleToRemove = GuardEffectHandle;
	UAbilitySystemComponent* ASC = GuardEffectASC.Get();
	GuardEffectHandle.Invalidate();
	GuardEffectASC.Reset();

	if (ASC)
	{
		// 이미 외부에서 제거된 핸들이면 false를 반환할 뿐 다른 GE에 영향 없음
		ASC->RemoveActiveGameplayEffect(HandleToRemove);
	}
}

bool ULB_GA_MonsterShieldCounter::ShouldReduceFrontalHit(const AActor* Attacker) const
{
	if (!IsActive() || !GuardEffectHandle.IsValid() || !IsValid(Attacker))
	{
		return false;
	}

	const FGameplayAbilityActorInfo* ActorInfo = GetCurrentActorInfo();
	const UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	const ALB_MeleeMonster* MeleeMonster = ActorInfo ? Cast<ALB_MeleeMonster>(ActorInfo->AvatarActor.Get()) : nullptr;
	if (!ASC || !MeleeMonster || MeleeMonster->IsDead() || Attacker == MeleeMonster
		|| GuardEffectASC.Get() != ASC
		|| !ASC->HasMatchingGameplayTag(TAG_State_Monster_Guarding)
		|| ASC->HasMatchingGameplayTag(TAG_State_Death))
	{
		return false;
	}

	// 서버에서 활성화 직전 확정된 좌우 방향(+1/-1)만 신뢰
	const float DirectionX = MeleeMonster->GetCombatDirectionX();
	if (!FMath::IsNearlyEqual(FMath::Abs(DirectionX), 1.f))
	{
		return false;
	}

	const FVector Delta = Attacker->GetActorLocation() - MeleeMonster->GetActorLocation();
	const FVector2D ToAttacker(Delta.X, Delta.Y);
	if (ToAttacker.ContainsNaN() || ToAttacker.SizeSquared() < FMath::Square(GuardMinPlanarDistance))
	{
		return false;
	}

	const FVector2D Facing(FMath::Sign(DirectionX), 0.f);
	const float HalfAngle = FMath::Clamp(FrontalHalfAngleDegrees, 0.f, 180.f);
	const float CosHalfAngle = FMath::Cos(FMath::DegreesToRadians(HalfAngle));
	return FVector2D::DotProduct(Facing, ToAttacker.GetSafeNormal()) >= CosHalfAngle;
}

float ULB_GA_MonsterShieldCounter::GetFrontalDamageMultiplier() const
{
	return FMath::IsFinite(FrontalDamageMultiplier) ? FMath::Clamp(FrontalDamageMultiplier, 0.f, 1.f) : 1.f;
}

bool ULB_GA_MonsterShieldCounter::HasValidGuardConfig() const
{
	const UGameplayEffect* GuardEffect = GuardEffectClass ? GuardEffectClass->GetDefaultObject<UGameplayEffect>() : nullptr;
	if (!GuardEffect || GuardEffect->DurationPolicy != EGameplayEffectDurationType::Infinite)
	{
		return false;
	}

	return GuardEffect->GetGrantedTags().HasTagExact(TAG_State_Monster_Guarding);
}
