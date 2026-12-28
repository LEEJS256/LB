// Fill out your copyright notice in the Description page of Project Settings.


#include "Data/LB_DA_HitVFXInfo.h"

#include "GameFramework/Actor.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

void ULB_DA_HitVFXInfo::SpawnHitVFX(const AActor* Target, const FVector& ImpactPoint, const FVector& HitDirection) const
{
	if (!VFX || !IsValid(Target) || Target->GetNetMode() == NM_DedicatedServer)
		return;

	const FVector BaseLocation = SpawnPoint == ELB_HitVFXLocation::ImpactPoint ? ImpactPoint : Target->GetActorLocation();

	// 이펙트 X축 = 타격 방향. 보정은 이펙트 자기 축 기준으로 먼저 적용
	const FVector Direction = HitDirection.IsNearlyZero() ? FVector::ForwardVector : HitDirection.GetSafeNormal();
	const FQuat Rotation = Direction.ToOrientationQuat() * RotationOffset.Quaternion();

	// 파라미터를 먼저 넣고 켜야 첫 프레임부터 색/크기가 맞는다
	UNiagaraComponent* Comp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		Target, VFX, BaseLocation + LocationOffset, Rotation.Rotator(), Scale, true, false);
	if (!Comp)
		return;

	for (const TPair<FName, float>& P : FloatParams)
	{
		Comp->SetVariableFloat(P.Key, P.Value);
	}
	for (const TPair<FName, FLinearColor>& P : ColorParams)
	{
		Comp->SetVariableLinearColor(P.Key, P.Value);
	}
	if (!AngleParamName.IsNone())
	{
		// 화면(XZ 평면)에서의 기울기
		const float Angle = FMath::RadiansToDegrees(FMath::Atan2(Direction.Z, Direction.X));
		Comp->SetVariableFloat(AngleParamName, (bInvertAngle ? -Angle : Angle) + AngleOffset);
	}
	Comp->Activate(true);
}
