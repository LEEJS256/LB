// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Character/Monster/LB_MonsterBase.h"
#include "GameplayAbilitySpec.h"
#include "LB_MeleeMonster.generated.h"

class ULB_MeleeHitboxComponent;

// 근접 공격 몬스터. GAS·초기화는 ALB_MonsterBase를 그대로 사용하고 Mesh에 부착된 공용 Hitbox만 추가
UCLASS(Blueprintable)
class LB_API ALB_MeleeMonster : public ALB_MonsterBase
{
	GENERATED_BODY()

public:
	ALB_MeleeMonster();

	UFUNCTION(BlueprintPure, Category = "LB|Hitbox")
	ULB_MeleeHitboxComponent* GetMeleeHitbox() const { return MeleeHitbox; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// 서버 전용. Target과의 월드 X 차이로 공격 방향(CombatDirectionX)을 설정하고 Hitbox에 적용. 차이가 거의 0이면 기존 방향 유지
	UFUNCTION(BlueprintCallable, Category = "LB|Combat")
	void SetCombatFacingFromTarget(AActor* TargetActor);

	// 복제되는 현재 공격 방향(+1/-1)
	UFUNCTION(BlueprintPure, Category = "LB|Combat")
	float GetCombatDirectionX() const;

	// 서버 전용. 적대·생존 Target을 확인하고 공격 방향을 정한 뒤 부여된 근접 공격 Spec 활성화를 요청
	// true는 활성화 요청 결과일 뿐 피해·완료 성공을 의미하지 않음. Target은 저장하지 않음
	UFUNCTION(BlueprintCallable, Category = "LB|Combat")
	bool RequestMeleeAttack(AActor* TargetActor);

	// 이미 부여된 ATK.Normal 몬스터 근접 공격 Spec 하나를 찾음. 없거나 여러 개면 경고 후 무효 Handle
	FGameplayAbilitySpecHandle FindMeleeAttackSpecHandle() const;

	// 서버 전용. MonsterData.AttackSkills 순서대로 지금 Target에 사용할 수 있는 전용 스킬 Spec을 중복 없이 수집
	// 미부여·중복 부여·기본공격과 같은 Spec·범위 밖·활성 중·CanActivateAbility 실패(쿨타임 등) 후보는 제외. 기본공격은 포함하지 않음
	void CollectAttackSkillCandidates(AActor* TargetActor, TArray<FGameplayAbilitySpecHandle>& OutHandles) const;

	// 서버 전용. 기본공격 Spec 또는 AttackSkills에 설정된 전용 Spec만 승인하고, 권한·Target·팀·해당 Spec 조건을 다시 확인한 뒤 활성화 요청
	// 활성화 직전 CombatDirectionX를 확정. true는 활성화 요청 결과일 뿐 피해·완료 성공을 의미하지 않음
	bool RequestAttackAbility(AActor* TargetActor, FGameplayAbilitySpecHandle SpecHandle);

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnRep_CombatDirectionX();

	// 근접 판정 Box. 기본값(NoCollision, Tick·복제 비활성)은 컴포넌트 설정을 그대로 사용
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LB|Hitbox")
	TObjectPtr<ULB_MeleeHitboxComponent> MeleeHitbox;

	// 공격 방향의 단일 원본. +1(Right) 또는 -1(Left). 서버에서만 변경하며 Hitbox에는 적용값으로만 전달
	UPROPERTY(ReplicatedUsing = OnRep_CombatDirectionX, VisibleInstanceOnly, Category = "LB|Combat")
	int8 CombatDirectionX = 1;

private:
	// 서버·생존·Target 유효·적대 팀·Target 생존·자신의 Attacking 미보유를 검사
	bool CanAttackTarget(AActor* TargetActor) const;

	// AttackSkills 항목 클래스와 정확히 일치하는 Spec이 하나일 때 그 Handle. 기본공격(Ability.Monster.Attack.Melee) Spec이면 무효
	FGameplayAbilitySpecHandle FindAttackSkillSpecHandle(const FLB_MonsterAttackSkillEntry& Entry) const;

	// 축별 범위가 유한·비음수이고 Target과의 X·Y·Z 절대 차이가 모두 범위 안인지
	bool IsTargetInSkillRange(const AActor* TargetActor, const FVector& MaxAxisDistance) const;

	// Spec이 유효하고 활성 중이 아니며 CanActivateAbility(쿨타임·태그 등)를 통과하는지
	bool CanActivateSpec(const FGameplayAbilitySpecHandle& Handle) const;

	// CombatDirectionX를 Hitbox 공격 방향에 적용
	void ApplyCombatDirectionToHitbox();

	// CombatDirectionX를 Mesh 상대 회전에 적용. 우측은 초기 회전, 좌측은 초기 회전 기준 Yaw +180
	// 초기 회전 캐시 전(BeginPlay 이전 OnRep)에는 적용하지 않음. CacheInitialMeshOffset() 갱신 때문에 const가 아님
	void ApplyCombatFacingToMesh();

	// BeginPlay에서 캐시한 Mesh의 초기(Right 기준) 상대 회전. 이후 좌우 전환에서 변경하지 않음
	FRotator BaseMeshRelativeRotation = FRotator::ZeroRotator;

	bool bBaseMeshRotationCached = false;
};
