// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/LB_AppearanceAnimInstance.h"

#include "Component/LB_AppearanceComponent.h"
#include "GameFramework/Actor.h"

void ULB_AppearanceAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	const AActor* OwnerActor = GetOwningActor();
	AppearanceComp = OwnerActor ? OwnerActor->FindComponentByClass<ULB_AppearanceComponent>() : nullptr;
}

void ULB_AppearanceAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	// 에디터 프리뷰나 외형 컴포넌트가 없는 액터(몬스터 등)는 기본값 1 유지
	const ULB_AppearanceComponent* Comp = AppearanceComp.Get();
	if (!Comp)
		return;

	const float Arm = FMath::Max(Comp->GetArmThickness(), KINDA_SMALL_NUMBER);

	RootScale = FVector(Comp->GetHeightScale());
	ArmScale = FVector(1.f, Arm, Arm);
	HandScale = FVector(1.f, 1.f / Arm, 1.f / Arm);
	HairScale = Comp->GetHairBoneScale();
}
