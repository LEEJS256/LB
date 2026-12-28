// Fill out your copyright notice in the Description page of Project Settings.


#include "Component/LB_MeleeHitboxComponent.h"

#include "DrawDebugHelpers.h"
#include "GameplayEffect.h"
#include "LB.h"
#include "GameFramework/Pawn.h"
#include "Object/Destructible/LB_DestructibleProp.h"

static TAutoConsoleVariable<bool> CVarLBShowMeleeHitbox(
	TEXT("LB.Debug.ShowMeleeHitbox"), false,
	TEXT("근접 판정 박스 표시"), ECVF_Cheat);

ULB_MeleeHitboxComponent::ULB_MeleeHitboxComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);

	// 기본 비활성: 판정 구간에서만 QueryOnly + Overlap Event 활성화
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCollisionObjectType(ECC_WorldDynamic);
	SetCollisionResponseToAllChannels(ECR_Ignore);
	SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	// 파괴 오브젝트(HitReceiver) 감지용. 실제 후보는 TryRegisterHit에서 클래스로 필터링
	SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	CanCharacterStepUpOn = ECB_No;
	SetHiddenInGame(true);
}

void ULB_MeleeHitboxComponent::BeginPlay()
{
	Super::BeginPlay();

	DefaultAttachParent = GetAttachParent();
	OnComponentBeginOverlap.AddDynamic(this, &ULB_MeleeHitboxComponent::HandleBeginOverlap);
}

void ULB_MeleeHitboxComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	DeactivateHitWindow();
	OnComponentBeginOverlap.RemoveDynamic(this, &ULB_MeleeHitboxComponent::HandleBeginOverlap);

	Super::EndPlay(EndPlayReason);
}

void ULB_MeleeHitboxComponent::BeginHitWindow(const FLB_MeleeHitboxSettings& Settings, const FLB_DamageType& HitDamage)
{
	// 이전 구간이 정리되지 않았더라도 새 구간은 깨끗한 상태에서 시작
	DeactivateHitWindow();

	bool bUseSocket = false;
	if (DefaultAttachParent && Settings.SocketName != NAME_None)
	{
		bUseSocket = DefaultAttachParent->DoesSocketExist(Settings.SocketName);
		if (!bUseSocket)
		{
			UE_LOG(LogLB, Warning, TEXT("%s: Socket '%s' not found on %s. Using character axes."),
			       *GetName(), *Settings.SocketName.ToString(), *GetNameSafe(DefaultAttachParent));
		}
	}

	if (bUseSocket)
	{
		// Socket 기준: Mesh Socket에 부착해 Mesh의 좌우 회전을 그대로 따름
		if (GetAttachParent() != DefaultAttachParent || GetAttachSocketName() != Settings.SocketName)
		{
			AttachToComponent(DefaultAttachParent, FAttachmentTransformRules::KeepRelativeTransform,
			                  Settings.SocketName);
		}

		SetBoxExtent(Settings.BoxExtent, false);
		SetRelativeLocationAndRotation(Settings.RelativeLocation, Settings.RelativeRotation);
	}
	else
	{
		ApplyCharacterSpaceSettings(Settings);
	}

	HitActors.Reset();
	CurrentHitDamage = HitDamage;
	CurrentSwingAngle = Settings.SwingAngle;
	CurrentExtraSwingAngles = Settings.ExtraSwingAngles;
	CurrentRandomOffsetAngle = FMath::Abs(Settings.RandomOffsetAngle);
	bHitWindowActive = true;

	SetGenerateOverlapEvents(true);
	SetCollisionEnabled(ECollisionEnabled::QueryOnly);

	// 활성화 직후 이미 Box 안에 있던 대상도 누락하지 않도록 현재 Overlap을 갱신해 확인
	UpdateOverlaps();

	TArray<UPrimitiveComponent*> CurrentOverlaps;
	GetOverlappingComponents(CurrentOverlaps);
	for (UPrimitiveComponent* OtherComp : CurrentOverlaps)
	{
		if (!bHitWindowActive)
		{
			// Delegate 처리 중 판정이 종료될 수 있음
			break;
		}
		TryRegisterHit(OtherComp ? OtherComp->GetOwner() : nullptr, OtherComp, nullptr);
	}
	

	if (ShouldDebugDraw())
	{
		ShapeColor = FColor::Red;
		SetHiddenInGame(false);
	}
}

void ULB_MeleeHitboxComponent::ApplyCharacterSpaceSettings(const FLB_MeleeHitboxSettings& Settings)
{
	AActor* OwnerActor = GetOwner();
	USceneComponent* CharacterRoot = OwnerActor ? OwnerActor->GetRootComponent() : nullptr;
	if (!CharacterRoot || CharacterRoot == this)
	{
		SetBoxExtent(Settings.BoxExtent, false);
		SetRelativeLocationAndRotation(Settings.RelativeLocation, Settings.RelativeRotation);
		return;
	}

	// Mesh는 기본 Yaw 오프셋과 좌우 회전을 가지므로 Mesh 로컬 축 대신 Character(Capsule)에 부착
	if (GetAttachParent() != CharacterRoot || GetAttachSocketName() != NAME_None)
	{
		AttachToComponent(CharacterRoot, FAttachmentTransformRules::KeepRelativeTransform);
	}

	// Actor 회전은 Controller를 따를 수 있으므로 이동/방향과 같은 월드 X(공격)/Y(깊이)/Z(높이) 축을 사용
	FVector Offset = Settings.RelativeLocation;
	FRotator Rotation = Settings.RelativeRotation;
	if (AttackDirectionX < 0.f)
	{
		// X축 거울 반전: 위치 X 반전, 회전은 Pitch/Yaw 반전(Roll 유지)
		Offset.X = -Offset.X;
		Rotation.Pitch = -Rotation.Pitch;
		Rotation.Yaw = -Rotation.Yaw;
	}

	SetBoxExtent(Settings.BoxExtent, false);
	SetWorldLocationAndRotation(OwnerActor->GetActorLocation() + Offset, Rotation);
}

void ULB_MeleeHitboxComponent::SetAttackDirectionX(float DirectionX)
{
	if (FMath::IsNearlyZero(DirectionX))
	{
		return;
	}

	AttackDirectionX = DirectionX > 0.f ? 1.f : -1.f;
}

FVector ULB_MeleeHitboxComponent::MakeSwingDirection(float SwingAngle, float DirectionX)
{
	// 정확히 수직이면 좌우 정보가 사라져 왼쪽 공격에서 이펙트가 뒤집히지 않으므로 1도만 앞으로 기울인다
	if (FMath::IsNearlyEqual(FMath::Abs(SwingAngle), 90.f, 1.f))
	{
		SwingAngle = SwingAngle > 0.f ? 89.f : -89.f;
	}

	const float Rad = FMath::DegreesToRadians(SwingAngle);
	const float Sign = DirectionX < 0.f ? -1.f : 1.f;
	return FVector(Sign * FMath::Cos(Rad), 0.f, FMath::Sin(Rad)).GetSafeNormal();
}

TArray<FVector> ULB_MeleeHitboxComponent::GetExtraSwingDirections() const
{
	TArray<FVector> Directions;
	Directions.Reserve(CurrentExtraSwingAngles.Num());
	for (const float Angle : CurrentExtraSwingAngles)
	{
		Directions.Add(MakeSwingDirection(Angle + CurrentAngleOffset, AttackDirectionX));
	}
	return Directions;
}

void ULB_MeleeHitboxComponent::EndHitWindow()
{
	DeactivateHitWindow();
}

void ULB_MeleeHitboxComponent::ForceEndHitWindow()
{
	DeactivateHitWindow();
}

void ULB_MeleeHitboxComponent::DeactivateHitWindow()
{
	SetHiddenInGame(true);
	bHitWindowActive = false;
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	HitActors.Reset();
	CurrentHitDamage = FLB_DamageType();
	CurrentSwingAngle = 0.f;
	CurrentExtraSwingAngles.Reset();
	CurrentRandomOffsetAngle = 0.f;
	CurrentAngleOffset = 0.f;
}

bool ULB_MeleeHitboxComponent::ShouldDebugDraw() const
{
#if !UE_BUILD_SHIPPING
	return bDebugDraw || CVarLBShowMeleeHitbox.GetValueOnGameThread();
#else
	return false;
#endif
}

void ULB_MeleeHitboxComponent::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                                  UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                                  const FHitResult& SweepResult)
{
	TryRegisterHit(OtherActor, OtherComp, bFromSweep ? &SweepResult : nullptr);
}

void ULB_MeleeHitboxComponent::TryRegisterHit(AActor* OtherActor, UPrimitiveComponent* OtherComp,
                                              const FHitResult* SweepResult)
{
	if (!bHitWindowActive || !IsValid(OtherActor))
	{
		return;
	}

	// 게임플레이 명중은 서버에서만 확정. 클라이언트의 Box는 표현/디버그 용도
	const AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !OwnerActor->HasAuthority())
	{
		return;
	}

	if (OtherActor == OwnerActor)
	{
		return;
	}

	// 명중 후보는 Pawn과 파괴 오브젝트만. 그 외 WorldDynamic(장비·Pickup·배경)은 제외
	if (!OtherActor->IsA<APawn>() && !OtherActor->IsA<ALB_DestructibleProp>())
	{
		return;
	}

	// 같은 판정 구간에서 대상당 1회만 명중
	bool bAlreadyHit = false;
	HitActors.Add(OtherActor, &bAlreadyHit);
	if (bAlreadyHit)
	{
		return;
	}

	FHitResult HitResult;
	if (SweepResult)
	{
		HitResult = *SweepResult;
	}
	else
	{
		const FVector TargetLocation = OtherComp ? OtherComp->GetComponentLocation() : OtherActor->GetActorLocation();
		const FVector HitNormal = (GetComponentLocation() - TargetLocation).GetSafeNormal();
		HitResult = FHitResult(OtherActor, OtherComp, TargetLocation, HitNormal);
	}

	// 히트 이펙트 랜덤 각도. 아래 화살표와 OnMeleeHit을 받는 GA가 같은 값을 쓰도록 여기서 한 번만 뽑는다
	CurrentAngleOffset = FMath::FRandRange(-CurrentRandomOffsetAngle, CurrentRandomOffsetAngle);

#if ENABLE_DRAW_DEBUG
	if (ShouldDebugDraw())
	{
		DrawDebugSphere(GetWorld(), HitResult.Location, 15.f, 8, FColor::Yellow, false, 1.f);

		// 휘두르는 방향 (히트 이펙트 방향)
		TArray<FVector> SwingDirections = GetExtraSwingDirections();
		SwingDirections.Insert(GetSwingDirection(), 0);
		for (const FVector& Direction : SwingDirections)
		{
			const FVector Swing = Direction * 60.f;
			DrawDebugDirectionalArrow(GetWorld(), HitResult.Location - Swing, HitResult.Location + Swing, 40.f,
			                          FColor::Cyan, false, 1.f, 0, 3.f);
		}
	}
#endif
	
	OnMeleeHit.Broadcast(OtherActor, HitResult, CurrentHitDamage);
}