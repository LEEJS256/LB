#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LB_GhostTrailActor.generated.h"

class UPoseableMeshComponent;
class UMaterialInstanceDynamic;

UCLASS()
class LB_API ALB_GhostTrailActor : public AActor
{
	GENERATED_BODY()

public:
	ALB_GhostTrailActor();

	void Init(USkeletalMeshComponent* SourceMesh, UMaterialInterface* GhostMaterial, float InLifetime);
	virtual void Tick(float DeltaSeconds) override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "LB|Ghost")
	TObjectPtr<UPoseableMeshComponent> PoseableMesh;

	UPROPERTY(EditDefaultsOnly, Category = "LB|Ghost")
	FName OpacityParamName = TEXT("Opacity");

private:
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MIDs;

	float Lifetime = 0.3f;
	float Elapsed = 0.f;
};