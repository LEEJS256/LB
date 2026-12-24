// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Utility/Save/LB_SaveTypes.h"
#include "LB_AppearancePreviewActor.generated.h"

class ULB_AppearanceComponent;
class ULB_DA_AppearanceOptions;
class UPointLightComponent;
class USceneCaptureComponent2D;
class USkeletalMeshComponent;
class UTextureRenderTarget2D;

/** 프리뷰 카메라가 보는 곳 */
UENUM(BlueprintType)
enum class ELB_PreviewView : uint8
{
	Body,	// 전신
	Face,	// 얼굴만 확대
	Hair	// 머리와 어깨까지
};

/**
 * 캐릭터 생성 화면의 3D 프리뷰 (BP_AppearancePreview_Rogue 등 유형마다 하나).
 * - 맵에 배치하지 않는다. 외형 페이지가 맵 아래 먼 곳에 스폰하고 닫을 때 지운다.
 * - 이 액터만 찍어서 렌더 타깃에 그리고, 위젯이 그 렌더 타깃을 이미지로 보여준다.
 * - 외형 적용은 인게임 캐릭터와 같은 ULB_AppearanceComponent를 쓴다.
 */
UCLASS(Abstract, Blueprintable)
class LB_API ALB_AppearancePreviewActor : public AActor
{
	GENERATED_BODY()

public:
	ALB_AppearancePreviewActor();

	virtual void Tick(float DeltaSeconds) override;

	/** 켜져 있을 때만 화면을 찍는다 */
	void SetPreviewActive(bool bActive);

	void ApplyAppearance(const FLB_AppearanceData& InAppearance);

	/** 범위를 맞춘 뒤의 현재 외형 */
	FLB_AppearanceData GetAppearance() const;

	const ULB_DA_AppearanceOptions* GetOptions() const;

	UTextureRenderTarget2D* GetRenderTarget() const { return RenderTarget; }

	void AddYaw(float DeltaYaw);
	void ResetYaw();

	void SetView(ELB_PreviewView NewView);

	/** +면 얼굴 쪽으로 확대, -면 전신 쪽으로 */
	void AddZoom(float Delta);

protected:
	virtual void BeginPlay() override;

	// ---- 컴포넌트 ----
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LB|Preview")
	TObjectPtr<USceneComponent> SceneRoot;

	/** 메시와 대기 애니메이션은 BP에서 지정 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LB|Preview")
	TObjectPtr<USkeletalMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LB|Preview")
	TObjectPtr<ULB_AppearanceComponent> AppearanceComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LB|Preview")
	TObjectPtr<USceneCaptureComponent2D> CaptureComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LB|Preview")
	TObjectPtr<UPointLightComponent> KeyLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LB|Preview")
	TObjectPtr<UPointLightComponent> FillLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LB|Preview")
	TObjectPtr<UPointLightComponent> RimLight;

	// ---- 카메라 ----
	/** 렌더 타깃 크기. 위젯 이미지도 같은 비율(2:3)로 둔다 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Preview")
	FIntPoint RenderSize = FIntPoint(800, 1200);

	UPROPERTY(EditDefaultsOnly, Category = "LB|Preview")
	FName HeadBoneName = TEXT("head");

	/** head 본에서 얼굴 중심까지의 높이 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Preview")
	float FaceHeightOffset = 2.f;

	/** 전신일 때 카메라가 보는 높이. 키를 바꿔도 고정이라 키 차이가 그대로 보인다 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Preview")
	float BodyFocusHeight = 88.f;

	UPROPERTY(EditDefaultsOnly, Category = "LB|Preview", meta = (ClampMin = "10"))
	float BodyDistance = 330.f;

	UPROPERTY(EditDefaultsOnly, Category = "LB|Preview", meta = (ClampMin = "10"))
	float FaceDistance = 55.f;

	/** Hair 시점의 확대 정도 (0 = 전신, 1 = 얼굴) */
	UPROPERTY(EditDefaultsOnly, Category = "LB|Preview", meta = (ClampMin = "0", ClampMax = "1"))
	float HairZoom = 0.8f;

	UPROPERTY(EditDefaultsOnly, Category = "LB|Preview", meta = (ClampMin = "0"))
	float CameraBlendSpeed = 7.f;

private:
	void UpdateCamera(float DeltaSeconds, bool bSnap);

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> RenderTarget;

	/** BP에서 맞춘 몸의 기본 방향 */
	FRotator BaseBodyRotation = FRotator::ZeroRotator;
	float Yaw = 0.f;

	/** 0 = 전신, 1 = 얼굴 */
	float TargetZoom = 0.f;
	float CurrentZoom = 0.f;
	FVector CurrentFocus = FVector::ZeroVector;
};
