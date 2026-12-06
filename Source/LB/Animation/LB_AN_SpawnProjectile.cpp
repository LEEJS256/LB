#include "Animation/LB_AN_SpawnProjectile.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Components/SkeletalMeshComponent.h"
#include "Data/LB_DA_VFXInfo.h"
#include "Object/Projectile/LB_SkillProjectile.h"
#include "Utility/LB_NativeGameplayTag.h"

ULB_AN_SpawnProjectile::ULB_AN_SpawnProjectile()
{
	ProjectileClass = ALB_SkillProjectile::StaticClass();
}

void ULB_AN_SpawnProjectile::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
									const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!MeshComp)
		return;

	AActor* Owner = MeshComp->GetOwner();
	if (!Owner)
		return;

	// 설정은 이 노티파이 인스턴스가 들고 있으므로 자기 자신을 넘긴다 (읽기 전용으로만 사용)
	FGameplayEventData Payload;
	Payload.EventTag = TAG_Event_Projectile_Spawn;
	Payload.Instigator = Owner;
	Payload.OptionalObject = this;
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Owner, TAG_Event_Projectile_Spawn, Payload);
}

FString ULB_AN_SpawnProjectile::GetNotifyName_Implementation() const
{
	// 몽타주 타임라인에 어떤 VFX를 몇 도로 쏘는지 보이도록
	const FString VFXName = VFXInfo ? VFXInfo->GetName() : TEXT("VFX 없음");
	if (FMath::IsNearlyZero(LaunchPitch))
		return FString::Printf(TEXT("Projectile: %s"), *VFXName);

	return FString::Printf(TEXT("Projectile: %s (%.0f°)"), *VFXName, LaunchPitch);
}