#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "GAS/GA/LB_GameplayAbility.h"
#include "LB_GA_BaseSkill.generated.h"

class UAnimMontage;
class UGameplayEffect;

/**
 * 모든 스킬 GA의 부모.
 * - 발동: 코스트/쿨타임 커밋 → 몽타주 재생 → 끝나면 종료
 * - 피해량 배율은 DA_SkillInfo의 DamagePercentPerLevel (스펙 SourceObject = DA, 스킬 레벨 = GetAbilityLevel())
 * - 피해 계산은 GE의 ULB_ExecCalc_Damage: max(1, (Attack - Armor) x 배율), 배율은 SetByCaller Data.DamageMultiplier
 * - 투사체: 스킬 몽타주에 LB Spawn Projectile 노티파이를 넣으면 그 프레임에 발사 (모든 스킬 공용, 별도 클래스 불필요)
 *   피해 레벨 = 스킬 레벨, 배율 = 노티파이 배율 x 스킬 레벨 배율, 노티파이에 GE가 없으면 DamageEffectClass
 * - 그 밖의 판정(근접/범위)은 자식이 OnSkillActivated / 노티파이 이벤트에서 구현
 * - 상태 태그는 컨벤션 표 기준으로 생성자에서 설정 (Ability.Skill / State.Action.Skill 등)
 * Cost/Cooldown GE는 BP Class Defaults에서 지정 (상세창이 여기서 수치를 읽는다)
 */
UCLASS(Abstract)
class LB_API ULB_GA_BaseSkill : public ULB_GameplayAbility
{
	GENERATED_BODY()

public:
	ULB_GA_BaseSkill();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                             const FGameplayAbilityActivationInfo ActivationInfo,
	                             const FGameplayEventData* TriggerEventData) override;

protected:
	/** 마스터 스킬 DT의 RowName. 피해량 배율 조회용 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Skill")
	FName SkillCode;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Skill")
	TObjectPtr<UAnimMontage> SkillMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Skill", meta = (ClampMin = "0.01"))
	float MontagePlayRate = 1.f;

	/** 기본 피해 GE (Executions에 ULB_ExecCalc_Damage). 노티파이/판정 구간에 GE가 없을 때 사용 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Skill")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	/** 몽타주 없이 즉시 끝나는 스킬(버프 등)은 true. OnSkillActivated 안에서 직접 EndAbility 호출 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Skill")
	bool bEndManually = false;

	/** 투사체 피해: 기본 GE = DamageEffectClass, 레벨 = 스킬 레벨, 추가 배율 = 스킬 레벨 배율(DA) */
	virtual void GetProjectileDamageParams(TSubclassOf<UGameplayEffect>& OutFallbackEffect, float& OutEffectLevel,
	                                       float& OutExtraMultiplier) const override;

	/** 자식 구현 지점: 커밋/몽타주 시작 직후 호출 (판정 바인딩, 이펙트 등) */
	virtual void OnSkillActivated(const FGameplayAbilityActorInfo* ActorInfo) {}

	/** 현재 스킬 레벨 (SkillComponent가 부여한 스펙 레벨) */
	UFUNCTION(BlueprintPure, Category = "LB|Skill")
	int32 GetSkillLevel() const { return FMath::Max(GetAbilityLevel(), 1); }

	/** DA의 레벨별 피해량 배율(%)을 1.0 단위 배율로 반환 (120% → 1.2). 데이터 없으면 1.0 */
	UFUNCTION(BlueprintPure, Category = "LB|Skill")
	float GetDamageMultiplier() const;

	/** 대상에게 기본 피해 GE 적용 (서버에서만). 배율 = 스킬 레벨 배율, 계산은 ExecCalc */
	void ApplyDamageTo(AActor* Target, const FHitResult& HitResult = FHitResult());

	UFUNCTION()
	void HandleMontageFinished();

	UFUNCTION()
	void HandleMontageCancelled();
};