// Fill out your copyright notice in the Description page of Project Settings.


#include "LB_GameplayAbility.h"

#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "Animation/LB_AN_SpawnProjectile.h"
#include "Character/LB_PlayerCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "LB.h"
#include "Object/Projectile/LB_SkillProjectile.h"
#include "Utility/LB_NativeGameplayTag.h"

void ULB_GameplayAbility::WaitProjectileSpawnEvent()
{
	UAbilityTask_WaitGameplayEvent* WaitTask =
		UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, TAG_Event_Projectile_Spawn, nullptr, false, true);
	WaitTask->EventReceived.AddDynamic(this, &ThisClass::HandleProjectileSpawnEvent);
	WaitTask->ReadyForActivation();
}

void ULB_GameplayAbility::GetProjectileDamageParams(TSubclassOf<UGameplayEffect>& OutFallbackEffect,
                                                    float& OutEffectLevel, float& OutExtraMultiplier) const
{
	OutFallbackEffect = nullptr;
	OutEffectLevel = GetAbilityLevel();
	OutExtraMultiplier = 1.f;
}

void ULB_GameplayAbility::HandleProjectileSpawnEvent(FGameplayEventData Payload)
{
	// 스폰은 서버만. 투사체가 복제돼서 클라에 보인다
	if (!HasAuthority(&CurrentActivationInfo))
		return;

	SpawnProjectileFromNotify(Cast<ULB_AN_SpawnProjectile>(Payload.OptionalObject.Get()));
}

ALB_SkillProjectile* ULB_GameplayAbility::SpawnProjectileFromNotify(const ULB_AN_SpawnProjectile* Notify)
{
	if (!Notify || !HasAuthority(&CurrentActivationInfo))
		return nullptr;

	if (!Notify->ProjectileClass || !Notify->VFXInfo)
	{
		UE_LOG(LogLB, Warning, TEXT("%s: Spawn Projectile notify has no ProjectileClass or VFXInfo."), *GetName());
		return nullptr;
	}

	AActor* Avatar = GetAvatarActorFromActorInfo();
	UWorld* World = Avatar ? Avatar->GetWorld() : nullptr;
	if (!World)
		return nullptr;

	const float DirX = GetFacingDirectionX();

	// 스폰 위치: 소켓 우선, 없으면 액터 위치 + 바라보는 방향 기준 오프셋
	const FVector& Offset = Notify->SpawnOffset;
	FVector SpawnLocation = Avatar->GetActorLocation() + FVector(Offset.X * DirX, Offset.Y, Offset.Z);
	if (const ACharacter* Character = Cast<ACharacter>(Avatar))
	{
		const USkeletalMeshComponent* Mesh = Character->GetMesh();
		if (Mesh && !Notify->SpawnSocketName.IsNone() && Mesh->DoesSocketExist(Notify->SpawnSocketName))
		{
			SpawnLocation = Mesh->GetSocketLocation(Notify->SpawnSocketName);
		}
	}

	// 발사 방향: 좌우는 Facing, 위아래는 노티파이의 LaunchPitch
	const FVector LaunchDirection = GetLaunchDirection(Notify->LaunchPitch);
	const FTransform SpawnTransform(LaunchDirection.Rotation(), SpawnLocation);

	ALB_SkillProjectile* Projectile = World->SpawnActorDeferred<ALB_SkillProjectile>(
		Notify->ProjectileClass, SpawnTransform, Avatar, Cast<APawn>(Avatar),
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Projectile)
		return nullptr;

	TSubclassOf<UGameplayEffect> FallbackEffect;
	float EffectLevel = 1.f;
	float ExtraMultiplier = 1.f;
	GetProjectileDamageParams(FallbackEffect, EffectLevel, ExtraMultiplier);

	// 노티파이에 GE가 없으면 GA 기본 GE로 채워서 넘긴다
	FLB_DamageType HitDamage = Notify->HitDamage;
	if (!HitDamage.DamageEffectClass)
	{
		HitDamage.DamageEffectClass = FallbackEffect;
	}

	Projectile->InitProjectile(Notify->VFXInfo, HitDamage, GetAbilitySystemComponentFromActorInfo(), EffectLevel,
	                           ExtraMultiplier, LaunchDirection);
	Projectile->InitVFXOverrides(Notify->VFXVelocityParamName, Notify->VFXFireRotationOffset);
	Projectile->SetDebugDraw(Notify->bDebugDrawCollision);
	Projectile->FinishSpawning(SpawnTransform);
	return Projectile;
}

float ULB_GameplayAbility::GetFacingDirectionX() const
{
	const AActor* Avatar = GetAvatarActorFromActorInfo();

	// 플레이어는 Facing 기준 (평타 Hitbox와 같은 기준)
	if (const ALB_PlayerCharacter* Player = Cast<ALB_PlayerCharacter>(Avatar))
		return Player->GetFacing() == ELB_FacingDirection::Left ? -1.f : 1.f;

	// 몬스터 등은 액터 정면 X 부호
	if (Avatar)
		return Avatar->GetActorForwardVector().X < 0.f ? -1.f : 1.f;

	return 1.f;
}

FVector ULB_GameplayAbility::GetLaunchDirection(float PitchDegrees) const
{
	const float DirX = GetFacingDirectionX();
	const float PitchRad = FMath::DegreesToRadians(FMath::Clamp(PitchDegrees, -89.f, 89.f));

	// 횡스크롤 평면(XZ) 안에서만 기울인다. 왼쪽을 볼 때도 아래(-)는 아래로 유지
	return FVector(DirX * FMath::Cos(PitchRad), 0.f, FMath::Sin(PitchRad)).GetSafeNormal();
}