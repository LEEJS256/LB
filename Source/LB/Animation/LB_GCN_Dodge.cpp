#include "LB_GCN_Dodge.h"
#include "GameFramework/Pawn.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Effect/LB_GhostTrailActor.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialParameterCollection.h"

ALB_GCN_Dodge::ALB_GCN_Dodge()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;

    bAutoDestroyOnRemove = true;
    AutoDestroyDelay = FadeOutTime;   // 페이드아웃 끝날 때까지 살아있게
    GhostClass = ALB_GhostTrailActor::StaticClass();
}


void ALB_GCN_Dodge::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    const float FadeTime = (TargetAlpha > CurrentAlpha) ? FadeInTime : FadeOutTime;
    CurrentAlpha = FMath::FInterpConstantTo(CurrentAlpha, TargetAlpha, DeltaSeconds, 1.f / FadeTime);
    ApplyBlur(CurrentAlpha);

    if (FMath::IsNearlyEqual(CurrentAlpha, TargetAlpha))
        SetActorTickEnabled(false);
}

bool ALB_GCN_Dodge::Recycle()
{
    // Cue 액터는 풀링돼서 재사용되므로 상태 초기화
    StopGhost();
    ResetBlur();
    return Super::Recycle();
}

void ALB_GCN_Dodge::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    StopGhost();
    // 페이드 도중 파괴돼도 블러가 남지 않게
    ResetBlur();
    Super::EndPlay(EndPlayReason);
}

void ALB_GCN_Dodge::ApplyBlur(float Value)
{
    if (!ScreenFXCollection)
        return;

    UKismetMaterialLibrary::SetScalarParameterValue(this, ScreenFXCollection, BlurParamName, Value);
}

void ALB_GCN_Dodge::ResetBlur()
{
    if (bIsLocal)
        ApplyBlur(0.f);

    bIsLocal = false;
    CurrentAlpha = 0.f;
    TargetAlpha = 0.f;
    SetActorTickEnabled(false);
}

bool ALB_GCN_Dodge::OnActive_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters)
{
    UE_LOG(LogTemp, Warning, TEXT("[GCN_Dodge] OnActive Target=%s NetMode=%d"), *GetNameSafe(MyTarget), (int32)GetNetMode());
    
    // 잔상: 모든 클라 (데디서버 제외)
    const ACharacter* Character = Cast<ACharacter>(MyTarget);
    if (Character && GetNetMode() != NM_DedicatedServer)
    {
        SourceMesh = Character->GetMesh();
        GetWorldTimerManager().SetTimer(GhostTimerHandle, this, &ThisClass::SpawnGhost, GhostSpawnInterval, true, 0.f);
    }

    // 블러: 본인 화면만
    bIsLocal = Character && Character->IsLocallyControlled();
    if (bIsLocal)
    {
        TargetAlpha = 1.f;
        SetActorTickEnabled(true);
    }
    return true;
}

bool ALB_GCN_Dodge::OnRemove_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters)
{
    StopGhost();

    if (bIsLocal)
    {
        TargetAlpha = 0.f;
        SetActorTickEnabled(true);
    }
    return true;
}

void ALB_GCN_Dodge::SpawnGhost()
{
    UE_LOG(LogTemp, Warning, TEXT("[GCN_Dodge] SpawnGhost Mesh=%d Class=%d Mat=%d"),
    SourceMesh.IsValid(), GhostClass != nullptr, GhostMaterial != nullptr);
    
    USkeletalMeshComponent* Mesh = SourceMesh.Get();
    if (!Mesh || !GhostClass || !GhostMaterial)
    {
        StopGhost();
        return;
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    ALB_GhostTrailActor* Ghost = GetWorld()->SpawnActor<ALB_GhostTrailActor>(GhostClass, Mesh->GetComponentTransform(), SpawnParams);
    if (!Ghost)
        return;

    Ghost->Init(Mesh, GhostMaterial, GhostLifetime);
}

void ALB_GCN_Dodge::StopGhost()
{
    GetWorldTimerManager().ClearTimer(GhostTimerHandle);
    SourceMesh.Reset();
}