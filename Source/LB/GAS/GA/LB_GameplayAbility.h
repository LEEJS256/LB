// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "LB_GameplayAbility.generated.h"

class ALB_SkillProjectile;
class ULB_AN_SpawnProjectile;
class UGameplayEffect;

/**
 * LB 공용 GA 베이스.
 * - 투사체: 몽타주의 LB Spawn Projectile 노티파이(Event.Projectile.Spawn)를 받아 서버에서 투사체를 스폰
 *   쓰려면 ActivateAbility에서 WaitProjectileSpawnEvent() 호출, 피해 레벨/배율은 GetProjectileDamageParams로 결정
 */
UCLASS()
class LB_API ULB_GameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

protected:
	/** Event.Projectile.Spawn 대기 시작. 노티파이가 여러 개면 그 수만큼 발사. 태스크는 EndAbility 때 같이 정리 */
	void WaitProjectileSpawnEvent();

	/**
	 * 투사체 피해 파라미터. 자식이 재정의
	 * @param OutFallbackEffect  노티파이에 GE가 없을 때 쓸 GE
	 * @param OutEffectLevel     GE 레벨
	 * @param OutExtraMultiplier 노티파이 배율에 곱할 값
	 */
	virtual void GetProjectileDamageParams(TSubclassOf<UGameplayEffect>& OutFallbackEffect, float& OutEffectLevel,
										   float& OutExtraMultiplier) const;

	/** 노티파이 설정으로 투사체 스폰 (서버 전용, 클라에선 nullptr) */
	ALB_SkillProjectile* SpawnProjectileFromNotify(const ULB_AN_SpawnProjectile* Notify);

	/** +1 오른쪽 / -1 왼쪽. 플레이어는 Facing, 그 외는 액터 정면 X 부호 */
	float GetFacingDirectionX() const;

	/** 바라보는 방향(±X) + 발사 각도(도)로 만든 발사 방향. 0도 = 수평, 음수 = 아래 */
	FVector GetLaunchDirection(float PitchDegrees) const;

private:
	UFUNCTION()
	void HandleProjectileSpawnEvent(FGameplayEventData Payload);
};