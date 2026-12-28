// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/GA/LB_GA_MonsterMeleeAttack.h"

#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Animation/AnimMontage.h"
#include "Character/Monster/LB_MeleeMonster.h"
#include "Component/LB_MeleeHitboxComponent.h"
#include "GameplayEffect.h"
#include "LB.h"
#include "Utility/LB_DamageUtility.h"
#include "Utility/LB_NativeGameplayTag.h"

ULB_GA_MonsterMeleeAttack::ULB_GA_MonsterMeleeAttack()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	// 몬스터는 클라이언트 예측 없이 서버에서만 공격. Montage·태그는 ASC 경로로 복제됨
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;

	// ALB_MeleeMonster::FindMeleeAttackSpecHandle이 정확 일치로 검색하는 계약 태그
	SetAssetTags(FGameplayTagContainer(TAG_Ability_Monster_Attack_Melee));

	// ActivationOwnedTags는 활성화 시 부여되고 EndAbility에서 자동 제거되므로 어떤 종료 경로에서도 남지 않음
	ActivationOwnedTags.AddTag(TAG_State_Action_Attacking);
	ActivationOwnedTags.AddTag(TAG_State_Block_Move);
	ActivationOwnedTags.AddTag(TAG_State_Block_Rotate);

	ActivationBlockedTags.AddTag(TAG_State_Death);
	ActivationBlockedTags.AddTag(TAG_State_Action_Attacking);
}

bool ULB_GA_MonsterMeleeAttack::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}

	if (!ActorInfo || !ActorInfo->IsNetAuthority())
	{
		return false;
	}

	const ALB_MeleeMonster* MeleeMonster = Cast<ALB_MeleeMonster>(ActorInfo->AvatarActor.Get());
	if (!MeleeMonster || MeleeMonster->IsDead())
	{
		return false;
	}

	// ActivationBlockedTags와 별개로 ASC 상태를 직접 확인해 중복 공격 요청을 거부
	const UAbilitySystemComponent* ASC = ActorInfo->AbilitySystemComponent.Get();
	if (!ASC || ASC->HasMatchingGameplayTag(TAG_State_Action_Attacking))
	{
		return false;
	}

	return true;
}

void ULB_GA_MonsterMeleeAttack::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	TArray<UAnimMontage*, TInlineAllocator<4>> AvailableMontages;
	if (AttackMontage)
	{
		AvailableMontages.Add(AttackMontage);
	}
	for (UAnimMontage* Montage : AdditionalAttackMontages)
	{
		if (Montage)
		{
			AvailableMontages.AddUnique(Montage);
		}
	}
	if (AvailableMontages.IsEmpty())
	{
		UE_LOG(LogLB, Warning, TEXT("%s: No attack montage is configured."), *GetName());
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// 명중 확정과 피해는 서버 권한. Montage 시작 전에 구독해 첫 판정 구간을 놓치지 않음
	// 공격 방향은 활성화 전에 SetCombatFacingFromTarget이 Hitbox에 적용한 값을 그대로 사용
	const ALB_MeleeMonster* MeleeMonster = Cast<ALB_MeleeMonster>(ActorInfo->AvatarActor.Get());
	if (ULB_MeleeHitboxComponent* Hitbox = MeleeMonster ? MeleeMonster->GetMeleeHitbox() : nullptr)
	{
		if (HasAuthority(&ActivationInfo))
		{
			Hitbox->OnMeleeHit.AddUniqueDynamic(this, &ULB_GA_MonsterMeleeAttack::OnMeleeHit);
			BoundHitbox = Hitbox;
		}
	}

	// 서버에서 이번 공격에 사용할 Montage를 고르고 기존 ASC 경로로 재생을 복제한다.
	if (AvailableMontages.Num() > 1)
	{
		AvailableMontages.RemoveSwap(LastAttackMontage.Get(), EAllowShrinking::No);
	}
	UAnimMontage* ChosenMontage = AvailableMontages[FMath::RandRange(0, AvailableMontages.Num() - 1)];
	UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this, NAME_None, ChosenMontage, MontagePlayRate);
	if (!MontageTask)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	MontageTask->OnCompleted.AddDynamic(this, &ULB_GA_MonsterMeleeAttack::OnMontageFinished);
	MontageTask->OnBlendOut.AddDynamic(this, &ULB_GA_MonsterMeleeAttack::OnMontageFinished);
	MontageTask->OnInterrupted.AddDynamic(this, &ULB_GA_MonsterMeleeAttack::OnMontageCancelled);
	// 재생 실패(AnimInstance 없음 등) 시에도 OnCancelled가 동기 호출되어 즉시 종료·정리됨
	MontageTask->OnCancelled.AddDynamic(this, &ULB_GA_MonsterMeleeAttack::OnMontageCancelled);
	LastAttackMontage = ChosenMontage;
	MontageTask->ReadyForActivation();
}

void ULB_GA_MonsterMeleeAttack::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// Montage가 NotifyEnd 전에 중단되거나 Ability가 취소(StateTree·사망)돼도 판정이 남지 않도록 정리
	// 이미 종료된 Ability에 대한 중복 EndAbility 호출(Blend Out 후 Completed 등)은 건너뜀
	if (IsEndAbilityValid(Handle, ActorInfo))
	{
		ULB_MeleeHitboxComponent* Hitbox = BoundHitbox.Get();
		if (!Hitbox)
		{
			const ALB_MeleeMonster* MeleeMonster = ActorInfo ? Cast<ALB_MeleeMonster>(ActorInfo->AvatarActor.Get()) : nullptr;
			Hitbox = MeleeMonster ? MeleeMonster->GetMeleeHitbox() : nullptr;
		}

		if (Hitbox)
		{
			Hitbox->ForceEndHitWindow();
		}
	}

	// 모든 종료 경로에서 명중 구독 해제 (중복 호출에도 안전)
	UnbindMeleeHit();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void ULB_GA_MonsterMeleeAttack::OnMeleeHit(AActor* HitActor, const FHitResult& HitResult, const FLB_DamageType& HitDamage)
{
	if (!IsActive() || !HasAuthority(&CurrentActivationInfo) || !IsValid(HitActor))
	{
		return;
	}

	// 피해 레벨 = 어빌리티 레벨, 배율 = 판정 구간 배율. 계산은 GE의 ULB_ExecCalc_Damage
	LBDamageUtility::ApplyHitDamage(GetAbilitySystemComponentFromActorInfo(), HitActor, HitDamage, DamageEffectClass,
	                                GetAbilityLevel(), 1.f, HitResult, GetAvatarActorFromActorInfo(), this);
}

void ULB_GA_MonsterMeleeAttack::UnbindMeleeHit()
{
	if (ULB_MeleeHitboxComponent* Hitbox = BoundHitbox.Get())
	{
		Hitbox->OnMeleeHit.RemoveDynamic(this, &ULB_GA_MonsterMeleeAttack::OnMeleeHit);
	}
	BoundHitbox.Reset();
}

void ULB_GA_MonsterMeleeAttack::OnMontageFinished()
{
	// Blend Out 이후 Completed가 이어서 오더라도 EndAbility는 이미 비활성 상태면 무시됨
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void ULB_GA_MonsterMeleeAttack::OnMontageCancelled()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}
