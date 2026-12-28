#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Utility/LB_DamageType.h"
#include "LB_SkillProjectile.generated.h"

class UBoxComponent;
class UProjectileMovementComponent;
class UNiagaraComponent;
class UAbilitySystemComponent;
class ULB_DA_VFXInfo;

/**
 * 투사체 (평타/스킬/모든 VFX 공용). LB Spawn Projectile 노티파이 설정으로 GA가 서버에서 스폰한다.
 * - 이동은 ProjectileMovement, 연출은 VFXInfo DA로 Niagara에 파라미터 주입. 클라에는 복제로 보임
 * - 피해는 근접 판정과 같은 LBDamageUtility::ApplyHitDamage 경로 (계산은 GE의 ULB_ExecCalc_Damage)
 * - GA가 먼저 끝나도 시전자 ASC로 단독 적용
 * - 판정은 서버에서만: 파괴 오브젝트(TryBreak) → 대상 검사 → 피해 GE + 추가 GE
 * 충돌 반경/관통 여부는 이 클래스의 BP 자식에서 조절
 */
UCLASS()
class LB_API ALB_SkillProjectile : public AActor
{
	GENERATED_BODY()

public:
	ALB_SkillProjectile();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/**
	 * SpawnActorDeferred 직후, FinishSpawning 전에 서버에서 호출.
	 * @param InHitDamage       GE가 채워진 피해 설정
	 * @param InSourceASC       시전자 ASC (GE 적용 주체)
	 * @param InEffectLevel     GE 레벨 (스킬 레벨, 평타는 1)
	 * @param InExtraMultiplier 피해 배율에 곱할 값 (스킬 레벨 배율, 평타는 1)
	 * @param InLaunchDirection 발사 방향 (XZ 평면, 좌우 + 각도 포함). 0이면 오른쪽
	 */
	void InitProjectile(const ULB_DA_VFXInfo* InVFXInfo, const FLB_DamageType& InHitDamage,
	                    UAbilitySystemComponent* InSourceASC, float InEffectLevel, float InExtraMultiplier,
	                    const FVector& InLaunchDirection);

	/**
	 * 노티파이의 연출 설정. InitProjectile과 같이 FinishSpawning 전에 서버에서 호출
	 * @param InVelocityParamName Niagara 속도 User 파라미터 이름. None이면 사용 안 함
	 * @param InFireRotationOffset 연출 회전 보정 (자기 축으로 날아가는 NS는 이동 방향도 바뀜)
	 */
	void InitVFXOverrides(FName InVelocityParamName, const FRotator& InFireRotationOffset);

	/** 판정 박스/명중 지점 표시. FinishSpawning 전에 서버에서 호출 (클라에도 복제) */
	void SetDebugDraw(bool bInDebugDraw);

protected:
	virtual void BeginPlay() override;

	/** 판정 박스. 크기는 VFXInfo의 CollisionExtent, 회전은 발사 방향 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LB|Projectile")
	TObjectPtr<UBoxComponent> Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LB|Projectile")
	TObjectPtr<UProjectileMovementComponent> Movement;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LB|Projectile")
	TObjectPtr<UNiagaraComponent> VFXComponent;

	/** true면 맞아도 계속 날아감 (검기류). false면 첫 명중에서 파괴 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Projectile")
	bool bPierce = true;

	/** 클라도 같은 연출/속도를 쓰도록 복제 (DA는 에셋이라 레퍼런스로 복제 가능) */
	UPROPERTY(ReplicatedUsing = OnRep_VFXInfo)
	TObjectPtr<const ULB_DA_VFXInfo> VFXInfo;

	/** 발사 방향 (단위 벡터). 클라도 같은 방향으로 시뮬레이션하도록 복제 */
	UPROPERTY(Replicated)
	FVector_NetQuantizeNormal LaunchDirection = FVector(1.f, 0.f, 0.f);

	/** 노티파이 연출 설정. 클라도 같은 연출을 하도록 복제 */
	UPROPERTY(Replicated)
	FName VFXVelocityParamName;

	UPROPERTY(Replicated)
	FRotator VFXFireRotationOffset = FRotator::ZeroRotator;

	/** 노티파이의 bDebugDrawCollision. 클라 화면에도 보이도록 복제 */
	UPROPERTY(Replicated)
	bool bDebugDraw = false;

	UFUNCTION()
	void OnRep_VFXInfo();

	UFUNCTION()
	void OnCollisionOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	                        int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:
	/** VFX 적용 + 속도 설정. BeginPlay/OnRep 어느 쪽이 먼저 와도 한 번만 */
	void ApplyVFXInfo();

	/** 서버 전용. 실제로 피해(또는 파괴)를 줬으면 true */
	bool TryApplyDamage(AActor* Target, const FHitResult& HitResult);

	/** 노티파이 체크박스 또는 콘솔 LB.Debug.Projectile */
	bool ShouldDebugDraw() const;

	// ---- 서버 전용 (복제 안 함) ----
	// HitVFX 등 에셋 참조가 GC되지 않도록 UPROPERTY
	UPROPERTY(Transient)
	FLB_DamageType HitDamage;

	TWeakObjectPtr<UAbilitySystemComponent> SourceASCWeak;

	float EffectLevel = 1.f;

	float ExtraMultiplier = 1.f;

	/** 같은 대상 중복 명중 방지 */
	TSet<TWeakObjectPtr<AActor>> HitActors;

	bool bVFXApplied = false;
};