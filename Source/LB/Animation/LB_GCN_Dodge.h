#pragma once

#include "CoreMinimal.h"
#include "GameplayCueNotify_Actor.h"
#include "LB_GCN_Dodge.generated.h"

class UMaterialParameterCollection;
class ALB_GhostTrailActor;

UCLASS()
class LB_API ALB_GCN_Dodge : public AGameplayCueNotify_Actor
{
	GENERATED_BODY()

public:
	ALB_GCN_Dodge();

	virtual void Tick(float DeltaSeconds) override;
	virtual bool OnActive_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) override;
	virtual bool OnRemove_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) override;
	virtual bool Recycle() override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditDefaultsOnly, Category = "LB|ScreenFX")
	TObjectPtr<UMaterialParameterCollection> ScreenFXCollection;

	UPROPERTY(EditDefaultsOnly, Category = "LB|ScreenFX")
	FName BlurParamName = TEXT("DodgeBlur");

	UPROPERTY(EditDefaultsOnly, Category = "LB|ScreenFX", meta = (ClampMin = "0.01"))
	float FadeInTime = 0.05f;

	UPROPERTY(EditDefaultsOnly, Category = "LB|ScreenFX", meta = (ClampMin = "0.01"))
	float FadeOutTime = 0.2f;


	UPROPERTY(EditDefaultsOnly, Category = "LB|Ghost")
	TSubclassOf<ALB_GhostTrailActor> GhostClass;

	UPROPERTY(EditDefaultsOnly, Category = "LB|Ghost")
	TObjectPtr<UMaterialInterface> GhostMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "LB|Ghost", meta = (ClampMin = "0.01"))
	float GhostSpawnInterval = 0.04f;

	UPROPERTY(EditDefaultsOnly, Category = "LB|Ghost", meta = (ClampMin = "0.01"))
	float GhostLifetime = 0.3f;

	
private:
	void ApplyBlur(float Value);
	void ResetBlur();

	void SpawnGhost();
	void StopGhost();

	TWeakObjectPtr<USkeletalMeshComponent> SourceMesh;
	FTimerHandle GhostTimerHandle;

	
	bool bIsLocal = false;
	float CurrentAlpha = 0.f;
	float TargetAlpha = 0.f;
};