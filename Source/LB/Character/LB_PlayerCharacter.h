// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "LB_CharacterBase.h"
#include "GameFramework/Character.h"
#include "LB_PlayerCharacter.generated.h"

class ALB_Equipment;
class ULB_GasComponent;
class ULB_EquipComponent;
class ULB_AppearanceComponent;
class ULB_MeleeHitboxComponent;
class ULB_BattleComponent;
class UMotionWarpingComponent;
class USpringArmComponent;
class UCameraComponent;
class UAbilitySystemComponent;
struct FOnAttributeChangeData;

// 벨트스크롤 캐릭터는 좌/우 두 방향만 가진다
UENUM(BlueprintType)
enum class ELB_FacingDirection : uint8
{
	Right,
	Left
};

UCLASS()
class LB_API ALB_PlayerCharacter : public ALB_CharacterBase, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ALB_PlayerCharacter();
#pragma region CommonFunction
	void SetSprinting(bool bSprinting);
	void BindDelegate();
	void OnSpeedChanged(const FOnAttributeChangeData& Data);

	ULB_GasComponent*	Get_GasComponent() const { return GasComp; }
	ULB_EquipComponent* Get_EquipComponent() const { return EquipComp; }

	ULB_AppearanceComponent* Get_AppearanceComponent() const { return AppearanceComp; }

	void GiveDefaultWeapon();

	// ---- 외형 테스트용 콘솔 명령 (~ 키). Shipping 빌드에서는 동작하지 않음 ----
	// 예: LB_Look Hair_02 0.8 1.05 1.2  (헤어ID, 머리 길이, 키, 팔굵기)
	UFUNCTION(Exec)
	void LB_Look(FName HairId, float HairLength, float Height, float ArmThickness);

	// 예: LB_HairColor 0.8 0.1 0.1
	UFUNCTION(Exec)
	void LB_HairColor(float R, float G, float B);

	// 예: LB_Face EyeSize 0.5  (모프를 만들어 등록한 뒤)
	UFUNCTION(Exec)
	void LB_Face(FName SliderId, float Value);
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Equip")
	TSubclassOf<ALB_Equipment> DefaultWeaponClass;
	// Controller와 후속 시스템이 공격 요청 진입점으로 사용하는 BattleComponent
	UFUNCTION(BlueprintPure, Category = "Combat")
	ULB_BattleComponent* GetBattleComponent() const { return BattleComp; }

	virtual void OnDeathFinished(AActor* Killer) override;   // 서버
#pragma  endregion

	//ASC = GAS본체
	// IAbilitySystemInterface: ULB_GasComponent가 연결한 PlayerState 소유 ASC를 반환 (InitGAS 전에는 nullptr)
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	// ALB_PlayerController가 IA_Move의 2D Axis 값을 전달할 때 호출 (Right:+X, Up:+Y 기준)
	void AddMoveInput(const FVector2D& Axis2D);

	ELB_FacingDirection GetFacing() const { return CurrentFacing; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode = 0) override;
	virtual void PossessedBy(AController* NewController) override; // 서버
	virtual void OnRep_PlayerState() override;

	void InitGAS();

	// PlayerState에 있는 외형을 내 메시에 적용 (리스폰해도 유지)
	void ApplyAppearanceFromPlayerState();

#pragma region FACING_AREA
	// X 입력 부호로 좌/우 방향을 결정 (Y 입력만 있으면 기존 방향 유지)
	void UpdateFacingFromInput(float HorizontalInput);

	// 소유 클라이언트는 즉시 반영, 변경이 있을 때만 서버로 전파
	void SetFacing(ELB_FacingDirection NewFacing);

	// BaseMeshRelativeRotation 기준으로 Mesh 상대 회전만 변경 (Actor 회전은 건드리지 않음)
	// CacheInitialMeshOffset()으로 ACharacter::BaseRotationOffset도 갱신해야 해서 const가 아님
	void ApplyFacingToMesh(ELB_FacingDirection Facing);

	UFUNCTION(Server, Reliable)
	void ServerSetFacing(ELB_FacingDirection NewFacing);

	UFUNCTION()
	void OnRep_Facing();

	// 서버 권한, OnRep으로 다른 클라이언트에 복제. 초기값은 Right
	UPROPERTY(ReplicatedUsing = OnRep_Facing, VisibleAnywhere, BlueprintReadOnly, Category = "LB|Facing")
	ELB_FacingDirection CurrentFacing = ELB_FacingDirection::Right;

	// 작은 아날로그 노이즈로 방향이 바뀌지 않도록 하는 X축 임계값
	static constexpr float FacingInputThreshold = 0.1f;

	// BeginPlay에서 캐싱하는 Mesh의 기본 상대 회전(Right 기준)
	FRotator BaseMeshRelativeRotation = FRotator::ZeroRotator;
#pragma endregion

#pragma region COMPONENT_AREA
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LB|Combat")
	TObjectPtr<class UMotionWarpingComponent> MotionWarpingComp;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Compoent|Camera")
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Compoent|Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Compoent|GAS")
	TObjectPtr<ULB_GasComponent> GasComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Compoent|GAS")
	TObjectPtr<ULB_EquipComponent> EquipComp;

	// 헤어 / 키 / 팔굵기 / 얼굴 슬라이더 적용. BP에서 Options(DA_Appearance_*)를 지정한다
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LB|Appearance")
	TObjectPtr<ULB_AppearanceComponent> AppearanceComp;


	// 근접 공격 판정 Box. 기본 비활성이며 판정 구간마다 Socket 또는 Character 축 + CurrentFacing 기준으로 배치
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<ULB_MeleeHitboxComponent> MeleeHitbox;

	// Normal/Strong 공격 요청의 공통 진입점. ASC는 Owner의 IAbilitySystemInterface로 조회하므로 별도 초기화 없음
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<ULB_BattleComponent> BattleComp;

	UPROPERTY(EditDefaultsOnly, Category = "LB|Default")
	FName DefaultWeaponItemCode;   // 마스터 DT의 행 이름

#pragma endregion

public:
	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

private:
	//달라기 관련
	bool bIsSprinting = false;
	bool bSpeedBound = false;
};
