#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Utility/LB_DamageType.h"
#include "LB_AN_SpawnProjectile.generated.h"

class ALB_SkillProjectile;
class ULB_DA_VFXInfo;

/**
 * 몽타주의 이 프레임에서 투사체를 쏜다. 평타/스킬 공용.
 * 투사체 설정(VFX, 피해, 스폰 위치)은 이 노티파이 인스턴스가 들고 있고,
 * Notify 시점에 Event.Projectile.Spawn을 보내면서 Payload.OptionalObject에 자기 자신을 담는다.
 * 이벤트를 기다리는 GA(ULB_GameplayAbility::WaitProjectileSpawnEvent)가 서버에서 스폰한다.
 * 몽타주는 서버/오너/시뮬레이티드 모두 재생되지만 스폰은 GA가 서버에서만 하므로 중복되지 않는다.
 * 프레임 정확도가 필요하면 노티파이의 Montage Tick Type을 Branching Point로.
 */
UCLASS(meta = (DisplayName = "LB Spawn Projectile"))
class LB_API ULB_AN_SpawnProjectile : public UAnimNotify
{
	GENERATED_BODY()

public:
	ULB_AN_SpawnProjectile();

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	                    const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;

	/** 비워두면 ALB_SkillProjectile 기본 클래스. 충돌 반경/관통은 BP 자식에서 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|Projectile")
	TSubclassOf<ALB_SkillProjectile> ProjectileClass;

	/** 연출 + 속도 + 수명 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|Projectile")
	TObjectPtr<ULB_DA_VFXInfo> VFXInfo;

	/** 피해 GE / 배율 / 추가 GE. GE를 비워두면 GA의 DamageEffectClass 사용 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|Damage", meta = (ShowOnlyInnerProperties))
	FLB_DamageType HitDamage;

	/** 스폰 위치 소켓. 메시에 없으면 액터 위치 + SpawnOffset */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|Spawn")
	FName SpawnSocketName;

	/** 소켓이 없을 때 쓰는 오프셋. X는 바라보는 방향 기준(앞 +), Z는 위 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|Spawn")
	FVector SpawnOffset = FVector(80.f, 0.f, 0.f);

	/**
	 * 발사 각도 (도). 0 = 수평, 음수 = 아래, 양수 = 위. 예: 공중에서 대각선 아래로 쏘기 = -45
	 * 좌우는 캐릭터가 바라보는 방향을 따르고, 각도는 좌우가 바뀌어도 그대로 적용된다
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|Spawn",
		meta = (ClampMin = "-89.0", ClampMax = "89.0", UIMin = "-89.0", UIMax = "89.0", Units = "Degrees"))
	float LaunchPitch = 0.f;

	/**
	 * Niagara가 스스로 날아가는 NS의 속도 '배율'(float) User 파라미터 이름 (예: Ezreal 계열 = SlashVelocity)
	 * 넣으면 스폰 시 이 파라미터에 DA Speed / DA VFXBaseSpeed를 넣고, 연출을 액터에서 분리해 월드에 둔다
	 * (연출은 Niagara가 스스로 날리고 판정 액터는 같은 속도로 따로 이동 → 같이 움직이는 것처럼 보임)
	 * 방향은 NS 자기 축이므로 VFXFireRotationOffset으로 발사 방향에 맞출 것
	 * 액터에 붙어서 따라가는 NS(GroundSlash 계열)는 None
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|VFX")
	FName VFXVelocityParamName;

	/**
	 * 연출 회전 보정 (발사 방향 = 액터 X 기준). X=Roll, Y=Pitch, Z=Yaw
	 * - 액터에 붙어서 따라가는 NS(GroundSlash 계열): 모양만 바뀐다
	 * - 자기(로컬) 축으로 날아가는 NS(Ezreal 계열): 이동 방향도 같이 바뀐다
	 *   NS의 이동 축을 발사 방향에 맞춰야 정면으로 날아가고 LaunchPitch도 먹는다 (예: Ezreal = Z(Yaw) 90)
	 * 판정은 액터가 DA Speed로 움직이므로, 스스로 날아가는 NS는 VFXVelocityParamName으로 속도를 맞출 것
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|VFX")
	FRotator VFXFireRotationOffset = FRotator::ZeroRotator;

	/** 켜면 이 노티파이로 나간 투사체의 판정 박스(빨강)와 명중 지점(노랑)을 표시. MeleeHitbox의 bDebugDraw와 같은 용도 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|Debug")
	bool bDebugDrawCollision = false;
};