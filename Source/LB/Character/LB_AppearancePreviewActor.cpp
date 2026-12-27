// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/LB_AppearancePreviewActor.h"

#include "Component/LB_AppearanceComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Data/LB_DA_AppearanceOptions.h"
#include "Engine/TextureRenderTarget2D.h"

ALB_AppearancePreviewActor::ALB_AppearancePreviewActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	// 카메라는 +X 쪽에 있고, 메시는 -90도 돌려서 +X를 보게 한다 (캐릭터와 같은 방식)
	BodyMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(SceneRoot);
	BodyMesh->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	AppearanceComp = CreateDefaultSubobject<ULB_AppearanceComponent>(TEXT("AppearanceComp"));

	CaptureComp = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("CaptureComp"));
	CaptureComp->SetupAttachment(SceneRoot);
	CaptureComp->SetRelativeLocationAndRotation(FVector(330.f, 0.f, 88.f), FRotator(0.f, 180.f, 0.f));
	CaptureComp->FOVAngle = 25.f;
	CaptureComp->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	CaptureComp->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	CaptureComp->bCaptureEveryFrame = false;	// 켜져 있을 때만 Tick에서 찍는다
	CaptureComp->bCaptureOnMovement = false;
	CaptureComp->bAlwaysPersistRenderingState = true;

	// 자동 노출이 켜져 있으면 얼굴을 확대할 때마다 밝기가 바뀐다
	FPostProcessSettings& PostProcess = CaptureComp->PostProcessSettings;
	PostProcess.bOverride_AutoExposureMethod = true;
	PostProcess.AutoExposureMethod = AEM_Manual;
	PostProcess.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	PostProcess.AutoExposureApplyPhysicalCameraExposure = false;
	PostProcess.bOverride_AutoExposureBias = true;
	PostProcess.AutoExposureBias = 0.f;

	auto SetupLight = [this](UPointLightComponent* Light, const FVector& Location, float Candelas, bool bShadow)
	{
		Light->SetupAttachment(SceneRoot);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetRelativeLocation(Location);
		Light->IntensityUnits = ELightUnits::Candelas;
		Light->Intensity = Candelas;
		Light->AttenuationRadius = 1000.f;
		Light->CastShadows = bShadow;
	};

	KeyLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("KeyLight"));
	SetupLight(KeyLight, FVector(250.f, -170.f, 230.f), 45.f, true);

	FillLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FillLight"));
	SetupLight(FillLight, FVector(250.f, 200.f, 120.f), 25.f, false);

	RimLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RimLight"));
	SetupLight(RimLight, FVector(-220.f, 120.f, 230.f), 40.f, false);
}

void ALB_AppearancePreviewActor::BeginPlay()
{
	Super::BeginPlay();

	BaseBodyRotation = BodyMesh->GetRelativeRotation();

	RenderTarget = NewObject<UTextureRenderTarget2D>(this);
	RenderTarget->RenderTargetFormat = RTF_RGBA16f;
	RenderTarget->ClearColor = FLinearColor::Black;
	RenderTarget->InitAutoFormat(FMath::Max(RenderSize.X, 16), FMath::Max(RenderSize.Y, 16));
	RenderTarget->UpdateResourceImmediate(true);

	CaptureComp->TextureTarget = RenderTarget;
	CaptureComp->ShowFlags.SetMotionBlur(false);
	CaptureComp->ShowFlags.SetFog(false);
	CaptureComp->ShowFlags.SetAtmosphere(false);

	// 액터째로 넣어야 나중에 붙는 헤어 컴포넌트까지 찍힌다
	CaptureComp->ShowOnlyActors.Add(this);

	if (!GetOptions())
		UE_LOG(LogTemp, Warning, TEXT("[Preview] %s의 AppearanceComp에 Options가 비어 있음"), *GetName());
}

void ALB_AppearancePreviewActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateCamera(DeltaSeconds, false);
	CaptureComp->CaptureSceneDeferred();
}

void ALB_AppearancePreviewActor::SetPreviewActive(bool bActive)
{
	SetActorTickEnabled(bActive);

	if (bActive)
		UpdateCamera(0.f, true);
}

void ALB_AppearancePreviewActor::ApplyAppearance(const FLB_AppearanceData& InAppearance)
{
	AppearanceComp->ApplyAppearance(InAppearance);

	// 맵 카메라에서는 멀리 있어서 그냥 두면 LOD와 텍스처가 낮게 잡힌다 (헤어도 같이 처리)
	TInlineComponentArray<USkeletalMeshComponent*> Meshes(this);
	for (USkeletalMeshComponent* Mesh : Meshes)
	{
		Mesh->bForceMipStreaming = true;
		Mesh->SetForcedLOD(1);	// 1 = LOD0
	}
}

FLB_AppearanceData ALB_AppearancePreviewActor::GetAppearance() const
{
	return AppearanceComp->GetAppearance();
}

const ULB_DA_AppearanceOptions* ALB_AppearancePreviewActor::GetOptions() const
{
	return AppearanceComp->GetOptions();
}

void ALB_AppearancePreviewActor::AddYaw(float DeltaYaw)
{
	Yaw = FRotator::NormalizeAxis(Yaw + DeltaYaw);
	BodyMesh->SetRelativeRotation(FRotator(0.f, Yaw, 0.f).Quaternion() * BaseBodyRotation.Quaternion());
}

void ALB_AppearancePreviewActor::ResetYaw()
{
	AddYaw(-Yaw);
}

void ALB_AppearancePreviewActor::SetView(ELB_PreviewView NewView)
{
	switch (NewView)
	{
	case ELB_PreviewView::Face:
		TargetZoom = 1.f;
		break;
	case ELB_PreviewView::Hair:
		TargetZoom = HairZoom;
		break;
	default:
		TargetZoom = 0.f;
		break;
	}
}

void ALB_AppearancePreviewActor::AddZoom(float Delta)
{
	TargetZoom = FMath::Clamp(TargetZoom + Delta, 0.f, 1.f);
}

void ALB_AppearancePreviewActor::UpdateCamera(float DeltaSeconds, bool bSnap)
{
	const FVector BodyFocus(0.f, 0.f, BodyFocusHeight);

	FVector FaceFocus = BodyFocus;
	if (BodyMesh->DoesSocketExist(HeadBoneName))
	{
		FaceFocus = GetActorTransform().InverseTransformPosition(BodyMesh->GetSocketLocation(HeadBoneName));
		FaceFocus.Z += FaceHeightOffset;
	}

	CurrentZoom = bSnap ? TargetZoom : FMath::FInterpTo(CurrentZoom, TargetZoom, DeltaSeconds, CameraBlendSpeed);

	const FVector TargetFocus = FMath::Lerp(BodyFocus, FaceFocus, CurrentZoom);
	CurrentFocus = bSnap ? TargetFocus : FMath::VInterpTo(CurrentFocus, TargetFocus, DeltaSeconds, CameraBlendSpeed);

	const float Distance = FMath::Lerp(BodyDistance, FaceDistance, CurrentZoom);
	CaptureComp->SetRelativeLocation(CurrentFocus + FVector(Distance, 0.f, 0.f));
}
