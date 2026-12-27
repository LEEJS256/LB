// Fill out your copyright notice in the Description page of Project Settings.


#include "LB_PlayerCharacter.h"

#include "AbilitySystemComponent.h"
#include "Component/LB_AppearanceComponent.h"
#include "Component/LB_BattleComponent.h"
#include "Component/LB_GasComponent.h"
#include "Component/LB_MeleeHitboxComponent.h"
#include "Component/LB_EquipComponent.h"
#include "Camera/CameraComponent.h"
#include "MotionWarpingComponent.h"
#include "Component/LB_InventoryComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Equipment/LB_Equipment.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameMode/LB_GameMode.h"
#include "GAS/Attribute/LB_AttributeSet.h"
#include "Net/UnrealNetwork.h"
#include "PlayerState/LB_PlayerState.h"
#include "Utility/LB_NativeGameplayTag.h"

// Sets default values
ALB_PlayerCharacter::ALB_PlayerCharacter()
{
	// 이동/입력은 Enhanced Input 이벤트로 처리하므로 Tick 불필요 (ALB_CharacterBase 기본값인 false 유지)

	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->JumpZVelocity = 700.f;
	GetCharacterMovement()->AirControl = 0.35f;

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->TargetArmLength = 400.f;
	SpringArm->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);

	GasComp = CreateDefaultSubobject<ULB_GasComponent>(TEXT("GasComp"));
	EquipComp = CreateDefaultSubobject<ULB_EquipComponent>(TEXT("EquipComp"));
	AppearanceComp = CreateDefaultSubobject<ULB_AppearanceComponent>(TEXT("AppearanceComp"));
	MeleeHitbox = CreateDefaultSubobject<ULB_MeleeHitboxComponent>(TEXT("MeleeHitbox"));
	MeleeHitbox->SetupAttachment(GetMesh());

	BattleComp = CreateDefaultSubobject<ULB_BattleComponent>(TEXT("BattleComp"));
	MotionWarpingComp = CreateDefaultSubobject<UMotionWarpingComponent>(TEXT("MotionWarping"));

	UCharacterMovementComponent* CMC = GetCharacterMovement();
	CMC->BrakingDecelerationWalking = 1800.f; //관성크기
	CMC->BrakingFrictionFactor = 0.f; // 마찰 항 제거 → 등감속이라 예측이 정확해짐
	CMC->bUseSeparateBrakingFriction = false;
}

void ALB_PlayerCharacter::SetSprinting(bool bSprinting)
{
	bIsSprinting = bSprinting;

	ULB_AttributeSet* AttributeSet = Get_GasComponent()->GetAttributeSet();

	// UE_LOG(LogTemp, Warning, TEXT("SprintWeight: %f"), AttributeSet->GetSprintWeight());
	// UE_LOG(LogTemp, Warning, TEXT("SprintSpeed: %f"), SprintSpeed);
	float WalkSpeed = AttributeSet->GetSpeed();
	float SprintSpeed = AttributeSet->GetSprintWeight() * WalkSpeed;
	GetCharacterMovement()->MaxWalkSpeed = bIsSprinting ? SprintSpeed : WalkSpeed;
}


void ALB_PlayerCharacter::BindDelegate()
{
	if (ULB_BattleComponent* pBattleComp = GetBattleComponent())
	{
		pBattleComp->BindCombatStateEvents(); // 중복 바인딩 방지
	}

	if (bSpeedBound) return;

	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();/* PS의 ASC 가져오기 */
	;
	if (!ASC) return; // 아직 준비 안 됐으면 패스

	ASC->GetGameplayAttributeValueChangeDelegate(ULB_AttributeSet::GetSpeedAttribute())
	   .AddUObject(this, &ALB_PlayerCharacter::OnSpeedChanged);

	bSpeedBound = true;

	// 초기값 한 번 반영
	GetCharacterMovement()->MaxWalkSpeed = ASC->GetNumericAttribute(ULB_AttributeSet::GetSpeedAttribute());
}

void ALB_PlayerCharacter::OnSpeedChanged(const FOnAttributeChangeData& Data)
{
	// UE_LOG(LogTemp, Warning, TEXT("Speed %.1f -> %.1f (Base %.1f)"),
	// Data.OldValue, Data.NewValue,
	// GetAbilitySystemComponent()->GetNumericAttributeBase(ULB_AttributeSet::GetSpeedAttribute()));

	GetCharacterMovement()->MaxWalkSpeed = Data.NewValue;
}


void ALB_PlayerCharacter::GiveDefaultWeapon()
{
	if (!HasAuthority())
		return;

	ALB_PlayerState* PS = GetPlayerState<ALB_PlayerState>();
	ULB_InventoryComponent* Inv = PS ? PS->Get_InventoryComponent() : nullptr;
	if (!Inv)
		return;

	// 장착하면 인벤토리에서 빠져서 장비창(EquippedItems)으로 가는 구조.
	// 리스폰이면 이미 장착 중인 무기가 있으니 새 Pawn에 무기 액터만 다시 붙인다 (GE는 PS의 ASC라 유지됨)
	if (Inv->ReattachEquippedWeapon())
		return;

	// 세이브에서 이어한 캐릭터가 맨손이면 무기를 벗어 둔 상태로 저장한 것이므로 기본 무기를 주지 않는다
	if (PS->IsProgressRestored())
		return;

	// 기본 무기 코드가 비어 있어도 위의 재부착은 해야 하므로 여기서 검사한다
	if (DefaultWeaponItemCode.IsNone())
		return;

	// PlayerState는 리스폰해도 유지되니까 인벤에 이미 있으면 AddItem 생략
	FGuid Id;
	if (!Inv->FindFirstEntryByCode(DefaultWeaponItemCode, Id))
	{
		if (Inv->AddItem(DefaultWeaponItemCode, 1) > 0)
			return; // 0이면 성공
		if (!Inv->FindFirstEntryByCode(DefaultWeaponItemCode, Id))
			return;
	}

	Inv->EquipItem(Id);
}

void ALB_PlayerCharacter::OnDeathFinished(AActor* Killer)
{
	Super::OnDeathFinished(Killer);
	// if (ALB_GameMode* GM = GetWorld()->GetAuthGameMode<ALB_GameMode>())
	// 	GM->OnPlayerDied(GetController(), Killer); 
}

UAbilitySystemComponent* ALB_PlayerCharacter::GetAbilitySystemComponent() const
{
	return GasComp ? GasComp->GetASC() : nullptr;
}

void ALB_PlayerCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ALB_PlayerCharacter, CurrentFacing);
}

// Called when the game starts or when spawned
void ALB_PlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Mesh의 현재(Right 기준) 상대 회전을 캐싱한 뒤, 초기 방향을 다시 적용해 서버/클라 모두 동일한 기준에서 시작
	BaseMeshRelativeRotation = GetMesh()->GetRelativeRotation();
	ApplyFacingToMesh(CurrentFacing);
}

void ALB_PlayerCharacter::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);

	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (!ASC)
		return; // GAS 초기화 전 (스폰 직후 등)

	const UCharacterMovementComponent* CMC = GetCharacterMovement();
	const bool bInAir = CMC->IsFalling() || CMC->IsFlying(); // 점프/낙하 + 공중콤보, MOVE_None(사망) 제외

	ASC->SetLooseGameplayTagCount(TAG_State_Movement_InAir, bInAir ? 1 : 0);
}

void ALB_PlayerCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	InitGAS();
	BindDeathTag(GetAbilitySystemComponent());
	BindDelegate();
	GiveDefaultWeapon();
	ApplyAppearanceFromPlayerState();
}

void ALB_PlayerCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	InitGAS();
	BindDeathTag(GetAbilitySystemComponent());
	BindDelegate();
	GiveDefaultWeapon();
	ApplyAppearanceFromPlayerState();
}

void ALB_PlayerCharacter::InitGAS()
{
	if (ALB_PlayerState* PS = GetPlayerState<ALB_PlayerState>())
	{
		GasComp->InitFromPlayerState(PS);
	}
}

void ALB_PlayerCharacter::ApplyAppearanceFromPlayerState()
{
	const ALB_PlayerState* PS = GetPlayerState<ALB_PlayerState>();
	if (PS && AppearanceComp)
		AppearanceComp->ApplyAppearance(PS->GetAppearance());
}

void ALB_PlayerCharacter::LB_Look(FName HairId, float HairLength, float Height, float ArmThickness)
{
#if !UE_BUILD_SHIPPING
	ALB_PlayerState* PS = GetPlayerState<ALB_PlayerState>();
	if (!PS)
		return;

	FLB_AppearanceData NewAppearance = PS->GetAppearance();
	NewAppearance.HairId = HairId;
	NewAppearance.HairLength = HairLength;
	NewAppearance.HeightScale = Height;
	NewAppearance.ArmThickness = ArmThickness;
	PS->RequestSetAppearance(NewAppearance);
#endif
}

void ALB_PlayerCharacter::LB_HairColor(float R, float G, float B)
{
#if !UE_BUILD_SHIPPING
	ALB_PlayerState* PS = GetPlayerState<ALB_PlayerState>();
	if (!PS)
		return;

	FLB_AppearanceData NewAppearance = PS->GetAppearance();
	NewAppearance.bUseHairColor = true;
	NewAppearance.HairColor = FLinearColor(R, G, B);
	PS->RequestSetAppearance(NewAppearance);
#endif
}

void ALB_PlayerCharacter::LB_Face(FName SliderId, float Value)
{
#if !UE_BUILD_SHIPPING
	ALB_PlayerState* PS = GetPlayerState<ALB_PlayerState>();
	if (!PS)
		return;

	FLB_AppearanceData NewAppearance = PS->GetAppearance();
	NewAppearance.SetFaceSlider(SliderId, Value);
	PS->RequestSetAppearance(NewAppearance);
#endif
}

void ALB_PlayerCharacter::AddMoveInput(const FVector2D& Axis2D)
{
	// 방향키 대각선 입력이 축 단독 입력보다 빨라지지 않도록 최대 크기 1로 clamp
	const FVector2D ClampedAxis = Axis2D.GetClampedToMaxSize(1.f);

	if (ClampedAxis.IsNearlyZero())
	{
		return;
	}

	// 방향 잠금과 이동 차단은 Ability별로 조합할 수 있도록 서로 독립적으로 판단
	const UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	//나중에 지울예정
	const bool bFacingLocked = ASC && (ASC->HasMatchingGameplayTag(TAG_State_Block_Rotate));
	const bool bMovementBlocked = ASC && (ASC->HasMatchingGameplayTag(TAG_State_Block_Move));

	//죽음 예외처리
	if (ASC && ASC->HasMatchingGameplayTag(TAG_State_Death))
	{
		return; // 이동, 방향 전환 둘 다 막음
	}

	if (!bFacingLocked)
	{
		UpdateFacingFromInput(ClampedAxis.X);
	}

	if (bMovementBlocked)
	{
		return;
	}

	// 월드 X: 화면 좌우(Right:+X / Left:-X), 월드 Y: 화면 깊이(Up:+Y / Down:-Y)
	AddMovementInput(FVector::ForwardVector, ClampedAxis.X);
	AddMovementInput(FVector::RightVector, ClampedAxis.Y);
}

void ALB_PlayerCharacter::UpdateFacingFromInput(float HorizontalInput)
{
	// X 입력이 임계값 이하면(Y 입력만 있거나 작은 노이즈) 기존 방향을 유지
	if (FMath::Abs(HorizontalInput) < FacingInputThreshold)
	{
		return;
	}

	SetFacing(HorizontalInput > 0.f ? ELB_FacingDirection::Right : ELB_FacingDirection::Left);
}

void ALB_PlayerCharacter::SetFacing(ELB_FacingDirection NewFacing)
{
	// 실제로 방향이 바뀔 때만 처리 (매 입력 프레임 RPC 전송 방지)
	if (CurrentFacing == NewFacing)
	{
		return;
	}

	// 소유 클라이언트/서버 모두 즉시 로컬 반영 (반응성 우선, 서버가 최종 권한)
	CurrentFacing = NewFacing;
	ApplyFacingToMesh(CurrentFacing);

	if (!HasAuthority())
	{
		ServerSetFacing(CurrentFacing);
	}
}

void ALB_PlayerCharacter::ApplyFacingToMesh(ELB_FacingDirection Facing)
{
	FRotator TargetRotation = BaseMeshRelativeRotation;
	if (Facing == ELB_FacingDirection::Left)
	{
		TargetRotation.Yaw += 180.f;
	}

	GetMesh()->SetRelativeRotation(TargetRotation);

	// CharacterMovementComponent의 네트워크 스무딩이 비로컬 인스턴스에서 매 틱
	// ACharacter::BaseRotationOffset(=PostInitializeComponents 시점의 Mesh 초기 회전)으로
	// Mesh Relative Rotation을 되돌리는 문제 수정. 현재 방향을 새 기준으로 갱신해 되돌림을 방지
	CacheInitialMeshOffset(GetMesh()->GetRelativeLocation(), TargetRotation);
}

void ALB_PlayerCharacter::ServerSetFacing_Implementation(ELB_FacingDirection NewFacing)
{
	SetFacing(NewFacing);
}

void ALB_PlayerCharacter::OnRep_Facing()
{
	ApplyFacingToMesh(CurrentFacing);
}

// Called to bind functionality to input
void ALB_PlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}
