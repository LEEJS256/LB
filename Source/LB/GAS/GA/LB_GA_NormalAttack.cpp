// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/GA/LB_GA_NormalAttack.h"

#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Animation/AnimMontage.h"
#include "Character/LB_PlayerCharacter.h"
#include "Component/LB_MeleeHitboxComponent.h"
#include "GameplayEffect.h"
#include "LB.h"
#include "Object/Destructible/LB_DestructibleProp.h"
#include "Component/LB_BattleComponent.h"
#include "Utility/LB_DamageUtility.h"
#include "PlayerState/LB_PlayerState.h"
#include "Utility/LB_DamageUtility.h"
#include "Utility/LB_NativeGameplayTag.h"

ULB_GA_NormalAttack::ULB_GA_NormalAttack()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	SetAssetTags(FGameplayTagContainer(TAG_Ability_Combo));

	// ActivationOwnedTags는 활성화 시 부여되고 EndAbility에서 자동 제거되므로 어떤 종료 경로에서도 남지 않음
	ActivationOwnedTags.AddTag(TAG_State_Action_Attacking);
	ActivationOwnedTags.AddTag(TAG_State_Block_Move);
	ActivationOwnedTags.AddTag(TAG_State_Block_Jump);
	ActivationOwnedTags.AddTag(TAG_State_Block_Rotate);

	// 콤보는 같은 GA 재발동 구조라 Action.Attacking은 넣지 않는다
	ActivationBlockedTags.AddTag(TAG_State_Action_Skill);
	ActivationBlockedTags.AddTag(TAG_State_Action_Dodge);
	ActivationBlockedTags.AddTag(TAG_State_Hit);
	ActivationBlockedTags.AddTag(TAG_State_Death);

	CancelAbilitiesWithTag.AddTag(TAG_Ability_Sprint);
}

void ULB_GA_NormalAttack::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                          const FGameplayAbilityActorInfo* ActorInfo,
                                          const FGameplayAbilityActivationInfo ActivationInfo,
                                          const FGameplayEventData* TriggerEventData)
{
	if (!AttackMontage)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	ALB_PlayerCharacter* Character = Cast<ALB_PlayerCharacter>(ActorInfo->AvatarActor.Get());


	const AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	if (ULB_MeleeHitboxComponent* Hitbox = Avatar ? Avatar->FindComponentByClass<ULB_MeleeHitboxComponent>() : nullptr)
	{
		// 판정 Box가 Character 클래스에 의존하지 않도록 이번 공격의 X 방향을 Montage 시작 전에 전달
		// 공격 중에는 Block.Rotate 태그로 방향이 고정되므로 활성화 시점 값으로 충분
		if (const ALB_PlayerCharacter* PlayerCharacter = Cast<ALB_PlayerCharacter>(Avatar))
		{
			Hitbox->SetAttackDirectionX(PlayerCharacter->GetFacing() == ELB_FacingDirection::Left ? -1.f : 1.f);
		}

		// 명중 확정과 피해는 서버 권한. Montage 시작 전에 구독해 첫 판정 구간을 놓치지 않음
		if (HasAuthority(&ActivationInfo))
		{
			Hitbox->OnMeleeHit.AddUniqueDynamic(this, &ULB_GA_NormalAttack::OnMeleeHit);
			BoundHitbox = Hitbox;
		}
	}
	ULB_BattleComponent* BattleComp = Character ? Character->GetBattleComponent() : nullptr;
	FName StartSection;
	if (!BattleComp || !BattleComp->ConsumeStartSection(StartSection))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}


	BattleComp->UpdateAttackWarpTarget();

	// 몽타주의 LB Spawn Projectile 노티파이 대기 (스폰은 서버에서만)
	WaitProjectileSpawnEvent();


	// CreatePlayMontageAndWaitProxy 마지막 인자들에 StartSection 전달
	UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this, NAME_None, AttackMontage, MontagePlayRate, StartSection);
	if (!MontageTask)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	MontageTask->OnCompleted.AddDynamic(this, &ULB_GA_NormalAttack::OnMontageFinished);
	MontageTask->OnBlendOut.AddDynamic(this, &ULB_GA_NormalAttack::OnMontageFinished);
	MontageTask->OnInterrupted.AddDynamic(this, &ULB_GA_NormalAttack::OnMontageCancelled);
	// 재생 실패(AnimInstance 없음 등) 시에도 OnCancelled가 호출되어 즉시 종료됨
	MontageTask->OnCancelled.AddDynamic(this, &ULB_GA_NormalAttack::OnMontageCancelled);
	MontageTask->ReadyForActivation();
}

void ULB_GA_NormalAttack::EndAbility(const FGameplayAbilitySpecHandle Handle,
                                     const FGameplayAbilityActorInfo* ActorInfo,
                                     const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility,
                                     bool bWasCancelled)
{
	// Montage가 NotifyEnd 전에 중단되거나 Ability가 취소돼도 판정이 남지 않도록 정리
	// 이미 종료된 Ability에 대한 중복 EndAbility 호출(Blend Out 후 Completed 등)은 건너뜀
	if (IsEndAbilityValid(Handle, ActorInfo))
	{
		const AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
		if (ULB_MeleeHitboxComponent* Hitbox = Avatar
			                                       ? Avatar->FindComponentByClass<ULB_MeleeHitboxComponent>()
			                                       : nullptr)
		{
			Hitbox->ForceEndHitWindow();
		}
	}

	// 모든 종료 경로에서 명중 구독 해제 (중복 호출에도 안전)
	UnbindMeleeHit();

	// State.Action.Attacking 등 OwnedTags는 Super::EndAbility에서 자동 제거
	ALB_PlayerCharacter* Character = ActorInfo ? Cast<ALB_PlayerCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	if (ULB_BattleComponent* BattleComp = Character ? Character->GetBattleComponent() : nullptr)
	{
		BattleComp->ResetCombo();
	}


	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void ULB_GA_NormalAttack::ReserveNextSection(FName NextSection)
{
	UAnimInstance* Anim = GetActorInfo().GetAnimInstance();
	if (!Anim || !AttackMontage)
		return;

	const FName Current = Anim->Montage_GetCurrentSection(AttackMontage);
	Anim->Montage_SetNextSection(Current, NextSection, AttackMontage);
}

void ULB_GA_NormalAttack::OnMeleeHit(AActor* HitActor, const FHitResult& HitResult, const FLB_DamageType& HitDamage)
{
	if (!IsActive() || !HasAuthority(&CurrentActivationInfo) || !IsValid(HitActor))
	{
		return;
	}

	// 파괴 오브젝트는 GAS 피해 대상이 아니므로 GE/ASC/Team 검사 전에 처리. 플레이어 Avatar만 파괴 가능
	if (ALB_DestructibleProp* Prop = Cast<ALB_DestructibleProp>(HitActor))
	{
		ALB_PlayerCharacter* PlayerAvatar = Cast<ALB_PlayerCharacter>(GetAvatarActorFromActorInfo());
		if (IsValid(PlayerAvatar))
		{
			const FVector ImpactDirection = (Prop->GetActorLocation() - PlayerAvatar->GetActorLocation()).GetSafeNormal();
			Prop->TryBreak(PlayerAvatar, HitResult.ImpactPoint, ImpactDirection);
			return;
		}
	}

	// 히트 이펙트 방향 = 이 판정 구간의 휘두르는 방향
	const ULB_MeleeHitboxComponent* Hitbox = BoundHitbox.Get();
	const FVector SwingDirection = Hitbox ? Hitbox->GetSwingDirection() : FVector::ZeroVector;
	const TArray<FVector> ExtraSwingDirections = Hitbox ? Hitbox->GetExtraSwingDirections() : TArray<FVector>();

	// 피해 레벨 1 고정, 배율 = 판정 구간 배율. 계산은 GE의 ULB_ExecCalc_Damage
	LBDamageUtility::ApplyHitDamage(GetAbilitySystemComponentFromActorInfo(), HitActor, HitDamage, DamageEffectClass,
	                                1.f, 1.f, HitResult, GetAvatarActorFromActorInfo(), this, SwingDirection,
	                                ExtraSwingDirections);
}

void ULB_GA_NormalAttack::GetProjectileDamageParams(TSubclassOf<UGameplayEffect>& OutFallbackEffect,
                                                    float& OutEffectLevel, float& OutExtraMultiplier) const
{
	OutFallbackEffect = DamageEffectClass;
	OutEffectLevel = 1.f;
	OutExtraMultiplier = 1.f;
}

void ULB_GA_NormalAttack::UnbindMeleeHit()
{
	if (ULB_MeleeHitboxComponent* Hitbox = BoundHitbox.Get())
	{
		Hitbox->OnMeleeHit.RemoveDynamic(this, &ULB_GA_NormalAttack::OnMeleeHit);
	}
	BoundHitbox.Reset();
}

void ULB_GA_NormalAttack::OnMontageFinished()
{
	// Blend Out 이후 Completed가 이어서 오더라도 EndAbility는 이미 비활성 상태면 무시됨
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void ULB_GA_NormalAttack::OnMontageCancelled()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}