#include "LB_GhostTrailActor.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

ALB_GhostTrailActor::ALB_GhostTrailActor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;

	PoseableMesh = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("PoseableMesh"));
	SetRootComponent(PoseableMesh);
	PoseableMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PoseableMesh->SetCastShadow(false);
}

void ALB_GhostTrailActor::Init(USkeletalMeshComponent* SourceMesh, UMaterialInterface* GhostMaterial, float InLifetime)
{
	if (!SourceMesh || !GhostMaterial)
	{
		Destroy();
		return;
	}

	Lifetime = FMath::Max(InLifetime, 0.01f);

	PoseableMesh->SetSkinnedAssetAndUpdate(SourceMesh->GetSkeletalMeshAsset());
	SetActorTransform(SourceMesh->GetComponentTransform());   // 메시 -90도 회전까지 그대로
	PoseableMesh->CopyPoseFromSkeletalComponent(SourceMesh);

	const int32 NumMaterials = PoseableMesh->GetNumMaterials();
	for (int32 i = 0; i < NumMaterials; ++i)
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(GhostMaterial, this);
		PoseableMesh->SetMaterial(i, MID);
		MIDs.Add(MID);
	}
}

void ALB_GhostTrailActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Elapsed += DeltaSeconds;
	const float Alpha = 1.f - FMath::Clamp(Elapsed / Lifetime, 0.f, 1.f);

	for (UMaterialInstanceDynamic* MID : MIDs)
	{
		if (MID)
			MID->SetScalarParameterValue(OpacityParamName, Alpha);
	}

	if (Elapsed >= Lifetime)
		Destroy();
}