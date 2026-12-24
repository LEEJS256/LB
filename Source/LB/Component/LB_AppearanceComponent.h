// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Utility/Save/LB_SaveTypes.h"
#include "LB_AppearanceComponent.generated.h"

class ULB_DA_AppearanceOptions;
class USkeletalMeshComponent;

/**
 * 외형 데이터를 실제 메시에 적용한다. 인게임 캐릭터와 생성 화면 프리뷰 액터가 같이 쓴다.
 * - 헤어: 몸 메시의 원래 머리 슬롯을 숨기고 헤어 메시를 자식으로 붙인다
 * - 키 / 팔굵기 / 머리 길이: ULB_AppearanceAnimInstance가 여기 값을 읽어 본 스케일로 처리
 *   (컴포넌트 스케일을 쓰지 않으므로 루트모션 거리와 캡슐은 그대로)
 * - 피부색: 몸 메시의 피부 슬롯(얼굴 + 몸) 머티리얼 파라미터
 * - 얼굴: 몸 메시의 모프 타깃
 * 복제는 하지 않는다. 데이터 복제는 ALB_PlayerState가 맡는다.
 */
UCLASS(ClassGroup = (LB), meta = (BlueprintSpawnableComponent))
class LB_API ULB_AppearanceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULB_AppearanceComponent();

	/** 범위를 맞춘 뒤 바로 적용한다. 여러 번 불러도 된다 (슬라이더 드래그) */
	UFUNCTION(BlueprintCallable, Category = "LB|Appearance")
	void ApplyAppearance(const FLB_AppearanceData& InAppearance);

	UFUNCTION(BlueprintPure, Category = "LB|Appearance")
	FLB_AppearanceData GetAppearance() const { return Appearance; }

	UFUNCTION(BlueprintPure, Category = "LB|Appearance")
	ULB_DA_AppearanceOptions* GetOptions() const { return Options; }

	// ---- 애님 인스턴스가 읽는 값 ----
	float GetHeightScale() const { return Appearance.HeightScale; }
	float GetArmThickness() const { return Appearance.ArmThickness; }
	FVector GetHairBoneScale() const { return HairBoneScale; }

protected:
	virtual void BeginPlay() override;
	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Appearance")
	TObjectPtr<ULB_DA_AppearanceOptions> Options;

private:
	USkeletalMeshComponent* GetBodyMesh() const;

	void RefreshHair(USkeletalMeshComponent* Body);
	void RefreshHairColor(USkeletalMeshComponent* Body);
	void RefreshSkinColor(USkeletalMeshComponent* Body);
	void RefreshFace(USkeletalMeshComponent* Body);

	void SetBodyHairVisible(USkeletalMeshComponent* Body, bool bVisible) const;
	void ApplyColorToSlot(USkeletalMeshComponent* Mesh, int32 MaterialIndex) const;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> HairMesh;

	UPROPERTY(Transient)
	FLB_AppearanceData Appearance;

	/** 지금 끼워져 있는 헤어 (같은 헤어면 메시를 다시 만들지 않음) */
	FName AppliedHairId;

	FVector HairBoneScale = FVector::OneVector;

	bool bApplied = false;
};
