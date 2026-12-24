// Fill out your copyright notice in the Description page of Project Settings.


#include "Component/LB_AppearanceComponent.h"

#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Data/LB_DA_AppearanceOptions.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"

ULB_AppearanceComponent::ULB_AppearanceComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void ULB_AppearanceComponent::BeginPlay()
{
	Super::BeginPlay();

	// PlayerState 데이터가 먼저 도착해 이미 적용됐으면 덮어쓰지 않는다
	if (!bApplied)
		ApplyAppearance(Appearance);
}

void ULB_AppearanceComponent::OnComponentDestroyed(bool bDestroyingHierarchy)
{
	if (IsValid(HairMesh))
		HairMesh->DestroyComponent();

	HairMesh = nullptr;
	Super::OnComponentDestroyed(bDestroyingHierarchy);
}

USkeletalMeshComponent* ULB_AppearanceComponent::GetBodyMesh() const
{
	const AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
		return nullptr;

	if (const ACharacter* OwnerCharacter = Cast<ACharacter>(OwnerActor))
		return OwnerCharacter->GetMesh();

	// 프리뷰 액터: 루트에서 가장 먼저 만든 스켈레탈 메시
	return OwnerActor->FindComponentByClass<USkeletalMeshComponent>();
}

void ULB_AppearanceComponent::ApplyAppearance(const FLB_AppearanceData& InAppearance)
{
	// 자기 자신의 값을 넘겨도 안전하게 먼저 만들어 둔다
	const FLB_AppearanceData NewAppearance = Options ? Options->MakeValid(InAppearance) : InAppearance;
	Appearance = NewAppearance;
	bApplied = true;

	// 선택지가 없으면 원래 메시 그대로 둔다
	if (!Options || GetNetMode() == NM_DedicatedServer)
		return;

	USkeletalMeshComponent* Body = GetBodyMesh();
	if (!Body)
		return;

	RefreshHair(Body);
	RefreshHairColor(Body);
	RefreshSkinColor(Body);
	RefreshFace(Body);
}

void ULB_AppearanceComponent::RefreshHair(USkeletalMeshComponent* Body)
{
	const FLB_HairOption* Option = Options->FindHair(Appearance.HairId);

	// ---- 길이 ----
	const float Length = Appearance.HairLength;
	const ELB_HairLengthAxis Axis = Option ? Option->LengthAxis : ELB_HairLengthAxis::X;
	switch (Axis)
	{
	case ELB_HairLengthAxis::Y:
		HairBoneScale = FVector(1.f, Length, 1.f);
		break;
	case ELB_HairLengthAxis::Z:
		HairBoneScale = FVector(1.f, 1.f, Length);
		break;
	case ELB_HairLengthAxis::Uniform:
		HairBoneScale = FVector(Length);
		break;
	default:
		HairBoneScale = FVector(Length, 1.f, 1.f);
		break;
	}

	// ---- 메시 ----
	const FName NewHairId = Option ? Option->HairId : NAME_None;
	if (NewHairId == AppliedHairId)
		return;

	USkeletalMesh* NewMesh = Option ? Option->Mesh.LoadSynchronous() : nullptr;
	if (Option && !NewMesh)
		UE_LOG(LogTemp, Warning, TEXT("[Appearance] 헤어 %s의 메시가 비어 있음 - 원래 머리 사용"), *NewHairId.ToString());

	AppliedHairId = NewHairId;

	if (!NewMesh)
	{
		if (IsValid(HairMesh))
			HairMesh->DestroyComponent();

		HairMesh = nullptr;
		SetBodyHairVisible(Body, true);
		return;
	}

	if (!IsValid(HairMesh))
	{
		HairMesh = NewObject<USkeletalMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		HairMesh->SetupAttachment(Body);
		HairMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		HairMesh->bUseAttachParentBound = true;
		HairMesh->RegisterComponent();

		// 몸 포즈가 먼저 나온 뒤에 따라가야 한 프레임 밀리지 않는다
		HairMesh->AddTickPrerequisiteComponent(Body);
	}

	// 이전 헤어의 머리색 머티리얼을 비우고 새 메시의 기본 머티리얼로 시작
	HairMesh->EmptyOverrideMaterials();
	HairMesh->SetSkeletalMesh(NewMesh);

	if (Options->HairAnimClass)
		HairMesh->SetAnimInstanceClass(Options->HairAnimClass);
	else
		HairMesh->SetLeaderPoseComponent(Body);

	SetBodyHairVisible(Body, false);
}

void ULB_AppearanceComponent::SetBodyHairVisible(USkeletalMeshComponent* Body, bool bVisible) const
{
	for (const FName& SlotName : Options->BodyHairSlots)
	{
		const int32 MaterialIndex = Body->GetMaterialIndex(SlotName);
		if (MaterialIndex == INDEX_NONE)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Appearance] 몸 메시에 %s 슬롯이 없음"), *SlotName.ToString());
			continue;
		}

		for (int32 LODIndex = 0; LODIndex < Body->GetNumLODs(); ++LODIndex)
			Body->ShowMaterialSection(MaterialIndex, 0, bVisible, LODIndex);
	}
}

void ULB_AppearanceComponent::RefreshHairColor(USkeletalMeshComponent* Body)
{
	if (IsValid(HairMesh))
	{
		for (int32 i = 0; i < HairMesh->GetNumMaterials(); ++i)
			ApplyColorToSlot(HairMesh, i);

		return;
	}

	for (const FName& SlotName : Options->BodyHairSlots)
	{
		const int32 MaterialIndex = Body->GetMaterialIndex(SlotName);
		if (MaterialIndex != INDEX_NONE)
			ApplyColorToSlot(Body, MaterialIndex);
	}
}

void ULB_AppearanceComponent::ApplyColorToSlot(USkeletalMeshComponent* Mesh, int32 MaterialIndex) const
{
	if (!Appearance.bUseHairColor)
	{
		// 색을 안 고른 상태 = 에셋 원래 색
		if (Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(MaterialIndex)))
			Mesh->SetMaterial(MaterialIndex, nullptr);

		return;
	}

	// 이미 MID면 엔진이 그대로 돌려준다
	UMaterialInstanceDynamic* MID = Mesh->CreateDynamicMaterialInstance(MaterialIndex);
	if (!MID)
		return;

	for (const FLB_HairColorParam& Param : Options->HairColorParams)
	{
		FLinearColor Color = Appearance.HairColor * Param.Brightness;
		Color.A = 1.f;
		MID->SetVectorParameterValue(Param.ParamName, Color);
	}
}

void ULB_AppearanceComponent::RefreshSkinColor(USkeletalMeshComponent* Body)
{
	if (Options->SkinColorParam.IsNone())
		return;

	for (const FName& SlotName : Options->SkinSlots)
	{
		const int32 MaterialIndex = Body->GetMaterialIndex(SlotName);
		if (MaterialIndex == INDEX_NONE)
			continue;

		UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Body->GetMaterial(MaterialIndex));

		// 색을 고른 적이 없으면 원래 머티리얼을 그대로 둔다
		if (!MID && !Appearance.bUseSkinColor)
			continue;

		if (!MID)
			MID = Body->CreateDynamicMaterialInstance(MaterialIndex);

		// 텍스처에 곱하는 색이라 흰색이 원래 피부색이다
		if (MID)
			MID->SetVectorParameterValue(Options->SkinColorParam, Appearance.bUseSkinColor ? Appearance.SkinColor : FLinearColor::White);
	}
}

void ULB_AppearanceComponent::RefreshFace(USkeletalMeshComponent* Body)
{
	// 여러 슬라이더가 같은 모프를 써도 덮어쓰지 않게 먼저 합친다.
	// 0인 모프도 넣어야 슬라이더를 되돌렸을 때 원래 모양으로 돌아온다
	TMap<FName, float> Weights;

	auto AddMorphs = [&Weights](const TArray<FLB_MorphWeight>& Morphs, float Amount)
	{
		for (const FLB_MorphWeight& Morph : Morphs)
		{
			if (Morph.MorphName.IsNone())
				continue;

			Weights.FindOrAdd(Morph.MorphName) += Morph.MaxWeight * Amount;
		}
	};

	for (const FLB_FaceSliderOption& Slider : Options->FaceSliders)
	{
		const float Value = Appearance.GetFaceSlider(Slider.SliderId);
		AddMorphs(Slider.PositiveMorphs, FMath::Max(Value, 0.f));
		AddMorphs(Slider.NegativeMorphs, FMath::Max(-Value, 0.f));
	}

	for (const TPair<FName, float>& Weight : Weights)
		Body->SetMorphTarget(Weight.Key, Weight.Value);
}
