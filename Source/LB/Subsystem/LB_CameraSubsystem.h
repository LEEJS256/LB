// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Tickable.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "LB_CameraSubsystem.generated.h"

class UDataTable;
class UCameraShakeBase;
class USpringArmComponent;
class APlayerController;
struct FLB_DT_CameraShake;

/**
 * 카메라 매니저 설정. ALB_PlayerController(BP) Class Defaults에서 값을 정하고 SetupInputComponent에서 넘겨준다
 */
USTRUCT(BlueprintType)
struct FLB_CameraSettings
{
	GENERATED_BODY()

	// 동시에 재생할 수 있는 최대 쉐이크 개수. 넘으면 가장 오래된 것부터 끈다 (0이면 제한 없음)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shake", meta = (ClampMin = "0"))
	int32 MaxActiveShakes = 3;

	// ---- 휠 줌 (SpringArm TargetArmLength) ----
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zoom", meta = (ClampMin = "0"))
	float MinArmLength = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zoom", meta = (ClampMin = "0"))
	float MaxArmLength = 1200.f;

	// 휠 한 칸당 변화량
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zoom", meta = (ClampMin = "0"))
	float ZoomStep = 50.f;

	// FInterpTo 속도 (클수록 빨리 따라감)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zoom", meta = (ClampMin = "0"))
	float ZoomInterpSpeed = 10.f;

	// ---- 우클릭 회전 (마우스 X = Yaw, 마우스 Y = Pitch) ----
	// 마우스 이동 1당 회전 각도(도)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orbit", meta = (ClampMin = "0"))
	float OrbitSensitivity = 0.5f;

	// 좌우 최대 회전 각도(도). 0이면 제한 없음
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orbit", meta = (ClampMin = "0", ClampMax = "180"))
	float MaxOrbitYaw = 60.f;

	// 위아래 최대 회전 각도(도). 시작 각도 기준 ±값
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orbit", meta = (ClampMin = "0", ClampMax = "80"))
	float MaxOrbitPitch = 30.f;

	// 마우스를 위로 올렸을 때 카메라가 아래로 내려가게(위를 올려다보게) 하려면 true
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orbit")
	bool bInvertOrbitPitch = false;

	// 우클릭을 놓았을 때 원래 각도로 돌아가는 FInterpTo 속도
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orbit", meta = (ClampMin = "0"))
	float OrbitReturnSpeed = 8.f;
};

/**
 * 로컬 플레이어 전용 카메라 매니저.
 * - 쉐이크: 태그 → BP_GameInstance의 CameraShakeData(DT, FLB_DT_CameraShake) → PlayerCameraManager::StartCameraShake
 * - 휠 줌: Pawn의 SpringArm TargetArmLength를 Clamp + FInterpTo
 * - 우클릭 회전: 누르는 동안 SpringArm을 Yaw/Pitch로 돌리고, 놓으면 원래 각도로 보간 복귀
 *   (ControlRotation은 Actor 회전/복제에 엮여 있어서 건드리지 않고 Arm만 로컬에서 돌린다)
 * LocalPlayer마다 하나씩 생기고 데디 서버에는 없음 → 복제/RPC 없이 본인 화면만 처리한다.
 */
UCLASS()
class LB_API ULB_CameraSubsystem : public ULocalPlayerSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	static ULB_CameraSubsystem* Get(const APlayerController* PC);

	// Actor가 로컬 조종 Pawn일 때만 쉐이크 재생 (AN/GCN/피격 등 모든 클라에서 불리는 곳용)
	UFUNCTION(BlueprintCallable, Category = "LB|Camera", meta = (DefaultToSelf = "Actor"))
	static bool PlayShakeForActor(const AActor* Actor, FGameplayTag ShakeTag, float ScaleMultiplier = 1.f);

	void SetCameraSettings(const FLB_CameraSettings& InSettings) { Settings = InSettings; }

#pragma region Shake
	UFUNCTION(BlueprintCallable, Category = "LB|Camera")
	bool PlayShake(FGameplayTag ShakeTag, float ScaleMultiplier = 1.f);

	UFUNCTION(BlueprintCallable, Category = "LB|Camera")
	void StopAllShakes(bool bImmediately = true);

	// 옵션 세기 (0이면 끔, 1 기본)
	UFUNCTION(BlueprintCallable, Category = "LB|Camera")
	void SetShakeIntensity(float NewIntensity) { ShakeIntensity = FMath::Max(0.f, NewIntensity); }

	UFUNCTION(BlueprintPure, Category = "LB|Camera")
	float GetShakeIntensity() const { return ShakeIntensity; }
#pragma endregion

#pragma region Zoom
	// IA_Zoom(Axis1D) 값. 휠 위(+) = 줌인, 아래(-) = 줌아웃
	void AddZoomInput(float AxisValue);
#pragma endregion

#pragma region Orbit
	// IA_CameraOrbit(우클릭) Started / Completed
	void BeginOrbit();
	void EndOrbit();

	// IA_CameraLook(Mouse XY, Axis2D) 값. 우클릭 중일 때만 반영
	void AddOrbitInput(const FVector2D& AxisValue);
#pragma endregion

	// FTickableGameObject: 줌 보간 / 회전 복귀 중에만 Tick
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override { return bZooming || bOrbitReturning; }
	virtual UWorld* GetTickableGameObjectWorld() const override;

private:
	const FLB_DT_CameraShake* FindShakeRow(const FGameplayTag& ShakeTag);
	APlayerController* GetPC() const;
	USpringArmComponent* FindSpringArm() const;
	void PruneActiveShakes();
	void TickZoom(float DeltaTime);
	void TickOrbitReturn(float DeltaTime);
	void ApplyOrbitRotation();
	void RestoreOrbitArm();

	UPROPERTY()
	TObjectPtr<UDataTable> ShakeTable;

	bool bTriedLoadTable = false;
	float ShakeIntensity = 1.f;
	FLB_CameraSettings Settings;

	// 카메라 매니저가 끝난 인스턴스를 풀링해서 재사용하므로 IsFinished로 걸러서 쓴다
	TArray<TWeakObjectPtr<UCameraShakeBase>> ActiveShakes;
	TMap<FGameplayTag, double> LastPlayTimes;

	TWeakObjectPtr<USpringArmComponent> ZoomArm;	// 리스폰으로 Pawn이 바뀌면 새 Arm 기준으로 다시 시작
	float TargetArmLength = 0.f;
	bool bZooming = false;

	// 회전 중인 Arm과 원래 설정 (복귀가 끝나면 되돌림)
	TWeakObjectPtr<USpringArmComponent> OrbitArm;
	FRotator OrbitBaseRotation = FRotator::ZeroRotator;
	bool bSavedUsePawnControlRotation = false;
	bool bSavedAbsoluteRotation = false;
	float OrbitYaw = 0.f;
	float OrbitPitch = 0.f;
	bool bOrbitHeld = false;
	bool bOrbitReturning = false;
};
