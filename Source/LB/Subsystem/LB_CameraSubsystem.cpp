// Fill out your copyright notice in the Description page of Project Settings.


#include "Subsystem/LB_CameraSubsystem.h"

#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Data/LB_DT_CameraShake.h"
#include "Engine/DataTable.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Subsystem/LB_GameInstance.h"

void ULB_CameraSubsystem::Deinitialize()
{
	ActiveShakes.Reset();
	LastPlayTimes.Reset();
	ZoomArm.Reset();
	bZooming = false;
	RestoreOrbitArm();

	Super::Deinitialize();
}

ULB_CameraSubsystem* ULB_CameraSubsystem::Get(const APlayerController* PC)
{
	const ULocalPlayer* LP = PC ? PC->GetLocalPlayer() : nullptr;
	if (!LP)
		return nullptr; // 서버의 원격 컨트롤러 / 데디 서버

	return LP->GetSubsystem<ULB_CameraSubsystem>();
}

bool ULB_CameraSubsystem::PlayShakeForActor(const AActor* Actor, FGameplayTag ShakeTag, float ScaleMultiplier)
{
	const APawn* Pawn = Cast<APawn>(Actor);
	if (!Pawn || !Pawn->IsLocallyControlled())
		return false; // 타 클라 화면은 흔들지 않음 (Simulated Proxy, 서버의 원격 Pawn, AI)

	ULB_CameraSubsystem* CameraSubsystem = Get(Cast<APlayerController>(Pawn->GetController()));
	if (!CameraSubsystem)
		return false;

	return CameraSubsystem->PlayShake(ShakeTag, ScaleMultiplier);
}

#pragma region Shake

bool ULB_CameraSubsystem::PlayShake(FGameplayTag ShakeTag, float ScaleMultiplier)
{
	if (!ShakeTag.IsValid() || ShakeIntensity <= 0.f || ScaleMultiplier <= 0.f)
		return false;

	const FLB_DT_CameraShake* Preset = FindShakeRow(ShakeTag);
	if (!Preset || !Preset->ShakeClass)
		return false;

	APlayerController* PC = GetPC();
	APlayerCameraManager* CameraManager = PC ? PC->PlayerCameraManager.Get() : nullptr;
	if (!CameraManager)
		return false;

	// 같은 태그 연속 요청 억제
	const double Now = PC->GetWorld()->GetTimeSeconds();
	if (const double* LastTime = LastPlayTimes.Find(ShakeTag))
	{
		if (Now - *LastTime < Preset->MinInterval)
			return false;
	}

	if (Preset->bStopPrevious)
	{
		CameraManager->StopAllInstancesOfCameraShake(Preset->ShakeClass, false);
	}

	// 최대 동시 개수 제한: 가장 오래된 것부터 끔
	PruneActiveShakes();
	while (Settings.MaxActiveShakes > 0 && ActiveShakes.Num() >= Settings.MaxActiveShakes)
	{
		if (UCameraShakeBase* Oldest = ActiveShakes[0].Get())
		{
			CameraManager->StopCameraShake(Oldest, false);
		}
		ActiveShakes.RemoveAt(0);
	}

	const float FinalScale = Preset->Scale * ScaleMultiplier * ShakeIntensity;
	UCameraShakeBase* Instance = CameraManager->StartCameraShake(Preset->ShakeClass, FinalScale);
	if (!Instance)
		return false;

	ActiveShakes.Add(Instance);
	LastPlayTimes.Add(ShakeTag, Now);
	return true;
}

void ULB_CameraSubsystem::StopAllShakes(bool bImmediately)
{
	if (APlayerController* PC = GetPC())
	{
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->StopAllCameraShakes(bImmediately);
		}
	}
	ActiveShakes.Reset();
}

void ULB_CameraSubsystem::PruneActiveShakes()
{
	ActiveShakes.RemoveAll([](const TWeakObjectPtr<UCameraShakeBase>& Shake)
	{
		return !Shake.IsValid() || Shake->IsFinished();
	});
}

#pragma endregion

#pragma region Zoom

void ULB_CameraSubsystem::AddZoomInput(float AxisValue)
{
	if (FMath::IsNearlyZero(AxisValue))
		return;

	USpringArmComponent* Arm = FindSpringArm();
	if (!Arm)
		return;

	// 처음이거나 리스폰으로 Arm이 바뀌었으면 현재 길이에서 시작
	if (ZoomArm.Get() != Arm)
	{
		ZoomArm = Arm;
		TargetArmLength = Arm->TargetArmLength;
	}

	// 휠 위(+) = 카메라가 가까워짐(줌인)
	TargetArmLength = FMath::Clamp(TargetArmLength - AxisValue * Settings.ZoomStep,
	                               Settings.MinArmLength, Settings.MaxArmLength);
	bZooming = true;
}

void ULB_CameraSubsystem::Tick(float DeltaTime)
{
	if (bZooming)
	{
		TickZoom(DeltaTime);
	}
	if (bOrbitReturning)
	{
		TickOrbitReturn(DeltaTime);
	}
}

void ULB_CameraSubsystem::TickZoom(float DeltaTime)
{
	USpringArmComponent* Arm = ZoomArm.Get();
	if (!Arm)
	{
		bZooming = false;
		return;
	}

	const float NewLength = FMath::FInterpTo(Arm->TargetArmLength, TargetArmLength, DeltaTime, Settings.ZoomInterpSpeed);
	if (FMath::IsNearlyEqual(NewLength, TargetArmLength, 0.5f))
	{
		Arm->TargetArmLength = TargetArmLength;
		bZooming = false;
		return;
	}

	Arm->TargetArmLength = NewLength;
}

#pragma endregion

#pragma region Orbit

void ULB_CameraSubsystem::BeginOrbit()
{
	USpringArmComponent* Arm = FindSpringArm();
	if (!Arm)
		return;

	// 복귀 중에 다시 누르면 현재 각도에서 이어서 돌림
	if (OrbitArm.Get() != Arm)
	{
		RestoreOrbitArm();

		OrbitArm = Arm;
		OrbitBaseRotation = Arm->GetTargetRotation();
		bSavedUsePawnControlRotation = Arm->bUsePawnControlRotation;
		bSavedAbsoluteRotation = Arm->IsUsingAbsoluteRotation();
		OrbitYaw = 0.f;
		OrbitPitch = 0.f;

		// Arm을 직접 돌리기 위해 ControlRotation 추종을 끄고 월드 기준 회전으로 고정
		Arm->bUsePawnControlRotation = false;
		Arm->SetUsingAbsoluteRotation(true);
		ApplyOrbitRotation();
	}

	bOrbitHeld = true;
	bOrbitReturning = false;
}

void ULB_CameraSubsystem::EndOrbit()
{
	bOrbitHeld = false;

	if (!OrbitArm.IsValid())
		return;

	bOrbitReturning = true;
}

void ULB_CameraSubsystem::AddOrbitInput(const FVector2D& AxisValue)
{
	if (!bOrbitHeld || AxisValue.IsNearlyZero())
		return;

	const APlayerController* PC = GetPC();
	if (!PC || PC->IsLookInputIgnored())
		return; // 인벤토리/채팅 등 UI가 열려 있으면 회전 안 함

	OrbitYaw += AxisValue.X * Settings.OrbitSensitivity;
	if (Settings.MaxOrbitYaw > 0.f)
	{
		OrbitYaw = FMath::Clamp(OrbitYaw, -Settings.MaxOrbitYaw, Settings.MaxOrbitYaw);
	}

	// 마우스 위(+Y) = Pitch 감소 = 카메라가 위로 올라가 내려다봄 (bInvertOrbitPitch면 반대)
	const float PitchInput = Settings.bInvertOrbitPitch ? AxisValue.Y : -AxisValue.Y;
	OrbitPitch = FMath::Clamp(OrbitPitch + PitchInput * Settings.OrbitSensitivity,
	                          -Settings.MaxOrbitPitch, Settings.MaxOrbitPitch);
	ApplyOrbitRotation();
}

void ULB_CameraSubsystem::TickOrbitReturn(float DeltaTime)
{
	if (!OrbitArm.IsValid())
	{
		bOrbitReturning = false;
		return;
	}

	OrbitYaw = FMath::FInterpTo(OrbitYaw, 0.f, DeltaTime, Settings.OrbitReturnSpeed);
	OrbitPitch = FMath::FInterpTo(OrbitPitch, 0.f, DeltaTime, Settings.OrbitReturnSpeed);
	if (FMath::IsNearlyZero(OrbitYaw, 0.1f) && FMath::IsNearlyZero(OrbitPitch, 0.1f))
	{
		RestoreOrbitArm();
		return;
	}
	ApplyOrbitRotation();
}

void ULB_CameraSubsystem::ApplyOrbitRotation()
{
	USpringArmComponent* Arm = OrbitArm.Get();
	if (!Arm)
		return;

	FRotator NewRotation = OrbitBaseRotation;
	NewRotation.Yaw += OrbitYaw;
	NewRotation.Pitch = FMath::Clamp(NewRotation.Pitch + OrbitPitch, -85.f, 85.f); // 뒤집힘 방지
	Arm->SetWorldRotation(NewRotation);
}

void ULB_CameraSubsystem::RestoreOrbitArm()
{
	if (USpringArmComponent* Arm = OrbitArm.Get())
	{
		Arm->SetUsingAbsoluteRotation(bSavedAbsoluteRotation);
		Arm->bUsePawnControlRotation = bSavedUsePawnControlRotation;
		if (!bSavedUsePawnControlRotation)
		{
			Arm->SetWorldRotation(OrbitBaseRotation);
		}
	}

	OrbitArm.Reset();
	OrbitYaw = 0.f;
	OrbitPitch = 0.f;
	bOrbitHeld = false;
	bOrbitReturning = false;
}

#pragma endregion

TStatId ULB_CameraSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(ULB_CameraSubsystem, STATGROUP_Tickables);
}

ETickableTickType ULB_CameraSubsystem::GetTickableTickType() const
{
	// CDO는 Tick 등록하지 않음
	return IsTemplate() ? ETickableTickType::Never : ETickableTickType::Conditional;
}

UWorld* ULB_CameraSubsystem::GetTickableGameObjectWorld() const
{
	const ULocalPlayer* LP = GetLocalPlayer();
	return LP ? LP->GetWorld() : nullptr;
}

const FLB_DT_CameraShake* ULB_CameraSubsystem::FindShakeRow(const FGameplayTag& ShakeTag)
{
	if (!ShakeTable && !bTriedLoadTable)
	{
		bTriedLoadTable = true;

		const ULocalPlayer* LP = GetLocalPlayer();
		if (const ULB_GameInstance* GI = LP ? Cast<ULB_GameInstance>(LP->GetGameInstance()) : nullptr)
		{
			ShakeTable = GI->CameraShakeData.LoadSynchronous();
		}
		ensureMsgf(ShakeTable, TEXT("BP_GameInstance에 CameraShakeData 지정 필요"));
	}

	if (!ShakeTable)
		return nullptr;

	// CameraShake.Hit.Big -> CameraShake.Hit -> CameraShake 순서로 탐색
	for (FGameplayTag Current = ShakeTag; Current.IsValid(); Current = Current.RequestDirectParent())
	{
		if (const FLB_DT_CameraShake* Row =
			ShakeTable->FindRow<FLB_DT_CameraShake>(Current.GetTagName(), TEXT("FindShakeRow"), false))
		{
			return Row;
		}
	}
	return nullptr;
}

APlayerController* ULB_CameraSubsystem::GetPC() const
{
	const ULocalPlayer* LP = GetLocalPlayer();
	return LP ? LP->GetPlayerController(LP->GetWorld()) : nullptr;
}

USpringArmComponent* ULB_CameraSubsystem::FindSpringArm() const
{
	const APlayerController* PC = GetPC();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	return Pawn ? Pawn->FindComponentByClass<USpringArmComponent>() : nullptr;
}
