// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "GameplayTagContainer.h"
#include "GAS/GA/LB_GameplayAbility.h"
#include "LB_GA_HitReact.generated.h"

class ACharacter;
class UAnimMontage;

/**
 * 피격 리액션 GA (플레이어/몬스터 공용).
 * - 트리거: Event.Hit (ULB_AttributeSet::HandleIncomingDamage가 살아있는 대상에게 서버에서 보냄)
 *   실제 이벤트는 Event.Hit.Light / Event.Hit.Heavy이고 부모 태그로 트리거된다. 세기는 판정의 FLB_DamageType::HitReactType
 * - 약피격: HitReactMontage의 LightHitSections(Hit_01~03) 중 랜덤 1개만 재생하고 끝 (섹션 링크 무시)
 * - 강피격: HeavyHitSections(KnockBack_01 / KnockBack_04) 중 랜덤, 크게 날아감. 섹션 링크는 몽타주 설정을 따름
 *   (KnockBack_01 → 02 → 02_ing(공중 루프) 로 이어 두면, 착지하는 순간 HeavyLandSection(KnockBack_03)으로 점프)
 * - 경직 시간: Light/HeavyStunDuration이 지나면 조작이 풀린다 (몽타주 길이와 별개).
 *   bKeepAnimAfterRecover=false면 그 시점에 GA 종료(모션 블렌드 아웃), true면 태그만 풀고 모션은 이어서 재생
 *   (이때 평타/스킬/대쉬를 쓰면 그 몽타주가 피격 몽타주를 끊고 GA가 끝남)
 * - 안전장치: MaxLight/HeavyDuration이 지나면 몽타주가 안 끝나도(루프 섹션, Auto Blend Out 꺼짐 등) 강제 종료
 * - 랜덤 값은 서버가 Payload.EventMagnitude에 넣어 보내므로 서버/본인 클라가 같은 섹션을 고른다
 * - ServerInitiated: 서버가 발동하고 플레이어면 본인 클라에서도 같이 실행 (몬스터는 서버에서만).
 *   몽타주는 ASC가 다른 클라에 복제해 준다.
 * - 활성 중 State.Hit + Block.Move + Block.Jump. ActivationOwnedTags를 쓰지 않고 서버가 Loose 태그(TagOnly 복제)로 붙였다 뗀다.
 *   (ServerInitiated + 연속 피격 재발동에서 클라 쪽 활성/종료 횟수가 어긋나면 OwnedTags 카운트가 남아
 *    모션은 끝났는데 State.Hit / Block.Move가 계속 붙어 있는 문제가 있었음 → 태그 카운트는 서버 한 곳에서만 관리)
 * - 발동 시 평타/스킬/대쉬/스프린트/몬스터 근접공격을 취소, 경직 중 다시 맞으면 처음부터 다시 (bRetriggerInstancedAbility)
 * - 공격자 반대쪽(X축)으로 넉백, 본인 화면이면 카메라 쉐이크 (약/강 따로)
 * - 히트스톱은 이 GA가 아니라 명중 시점(LBDamageUtility)에서 처리
 * PlayerDataAsset / MonsterDataAsset의 StartupGA에 BP 자식(GA_HitReact)을 넣어야 동작한다.
 */
UCLASS()
class LB_API ULB_GA_HitReact : public ULB_GameplayAbility
{
	GENERATED_BODY()

public:
	ULB_GA_HitReact();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	// 피격 몽타주 (AM_HitReact). 섹션 이름으로 약/강 모션을 고른다
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|HitReact")
	TObjectPtr<UAnimMontage> HitReactMontage;

	// 약피격 섹션. 이 중 랜덤 1개를 재생하고 그 섹션 끝에서 종료
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|HitReact")
	TArray<FName> LightHitSections;

	// 강피격(날아감) 섹션. 이 중 랜덤 1개에서 시작
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|HitReact")
	TArray<FName> HeavyHitSections;

	// true면 강피격은 몽타주 섹션 링크대로 이어서 재생 (KnockBack_01 → 02 → 02_ing → 03). false면 시작 섹션만
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|HitReact")
	bool bHeavyFollowSectionLinks = true;

	// 강피격 착지 섹션. 날아가는 중(공중 루프 포함) 땅에 닿으면 이 섹션으로 점프. None이면 점프 안 함
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|HitReact")
	FName HeavyLandSection = TEXT("KnockBack_03");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|HitReact", meta = (ClampMin = "0.01"))
	float MontagePlayRate = 1.f;

	// 약피격 경직 시간(초). 이 시간이 지나면 이동/공격/대쉬 가능. 0이면 몽타주 끝까지 경직
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|HitReact|Stun", meta = (ClampMin = "0.0", Units = "s"))
	float LightStunDuration = 0.35f;

	// 강피격 경직 시간(초). 0이면 몽타주 끝까지 (날아가서 착지 모션까지 다 보고 일어남)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|HitReact|Stun", meta = (ClampMin = "0.0", Units = "s"))
	float HeavyStunDuration = 0.f;

	// false: 경직 시간이 끝나면 GA 종료 (피격 모션 블렌드 아웃, 바로 Idle/이동)
	// true : 태그만 풀고 피격 모션은 끝까지 재생 (다른 행동을 하면 그 몽타주가 끊어줌)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|HitReact|Stun")
	bool bKeepAnimAfterRecover = false;

	// 안전장치: 이 시간이 지나면 몽타주가 안 끝나도 강제로 경직 해제 (0이면 끔)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|HitReact", meta = (ClampMin = "0.0", Units = "s"))
	float MaxLightDuration = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|HitReact", meta = (ClampMin = "0.0", Units = "s"))
	float MaxHeavyDuration = 4.f;

	// 몽타주/섹션이 없을 때 경직 시간(초)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|HitReact", meta = (ClampMin = "0.0", Units = "s"))
	float FallbackStunDuration = 0.3f;

	// ---- 넉백: 공격자 반대쪽(X축)으로 밀려나는 속도. 0이면 없음 ----
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|HitReact|Knockback", meta = (ClampMin = "0.0"))
	float LightKnockbackStrength = 300.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|HitReact|Knockback", meta = (ClampMin = "0.0"))
	float HeavyKnockbackStrength = 700.f;

	// 강피격 위쪽 속도 (날아가는 높이)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|HitReact|Knockback", meta = (ClampMin = "0.0"))
	float HeavyKnockbackUpward = 450.f;

	// 본인 화면에서만 재생되는 쉐이크 (DT_CameraShake 행 이름). None이면 쉐이크 없음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|HitReact", meta = (Categories = "CameraShake"))
	FGameplayTag LightCameraShakeTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|HitReact", meta = (Categories = "CameraShake"))
	FGameplayTag HeavyCameraShakeTag;

private:
	// 실제로 때린 액터. OptionalObject(EffectCauser) → Pawn인 Instigator → Context의 EffectCauser 순
	const AActor* FindHitSource(const FGameplayEventData* TriggerEventData) const;

	// Sections 중 RandomValue(0~1)로 하나 고름. 몽타주에 없는 이름은 건너뜀. 없으면 NAME_None
	FName PickSection(const TArray<FName>& Sections, float RandomValue) const;

	// DirectionX: +1 오른쪽 / -1 왼쪽으로 밀림
	void ApplyKnockback(float DirectionX, float Strength, float Upward) const;

	// 강피격 중 착지 → HeavyLandSection으로 점프 (서버/본인 클라 각각)
	UFUNCTION()
	void OnAvatarLanded(const FHitResult& Hit);

	void UnbindLanded();

	TWeakObjectPtr<ACharacter> BoundCharacter;

	// 이번 발동이 강피격이고 아직 착지 섹션으로 안 넘어갔으면 true
	bool bWaitingForLand = false;

	// 서버: State.Hit / Block.Move / Block.Jump (Loose, TagOnly 복제) 부여·제거. 중복 호출 안전
	void AddHitStateTags();
	void RemoveHitStateTags();

	// 서버에서 이번 발동에 태그를 붙였는지 (EndAbility에서 정확히 한 번만 떼기 위함)
	bool bHitStateTagsApplied = false;

	// 경직 시간 끝 → 조작 해제
	UFUNCTION()
	void OnStunFinished();

	UFUNCTION()
	void OnMontageFinished();

	UFUNCTION()
	void OnMontageCancelled();
};
