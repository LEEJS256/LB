#include "Object/Projectile/LB_SkillProjectile.h"

#include "AbilitySystemComponent.h"
#include "Components/BoxComponent.h"
#include "DrawDebugHelpers.h"
#include "Data/LB_DA_HitVFXInfo.h"
#include "Data/LB_DA_VFXInfo.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraComponent.h"
#include "Object/Destructible/LB_DestructibleProp.h"
#include "Utility/LB_DamageUtility.h"

namespace
{
	// 콘솔: LB.Debug.Projectile 1 → 투사체 판정 박스 표시 (0으로 끔). 새로 스폰되는 투사체부터 적용
	TAutoConsoleVariable<bool> CVarLBDebugProjectile(
		TEXT("LB.Debug.Projectile"),
		false,
		TEXT("1이면 스킬 투사체의 판정 박스(Collision)를 게임 화면에 표시"),
		ECVF_Cheat);
}

ALB_SkillProjectile::ALB_SkillProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	bReplicates = true;
	SetReplicateMovement(true);

	Collision = CreateDefaultSubobject<UBoxComponent>(TEXT("Collision"));
	Collision->InitBoxExtent(FVector(40.f, 40.f, 40.f));
	Collision->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Collision->SetGenerateOverlapEvents(true);
	SetRootComponent(Collision);

	VFXComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("VFX"));
	VFXComponent->SetupAttachment(Collision);
	VFXComponent->bAutoActivate = false;

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->UpdatedComponent = Collision;
	Movement->ProjectileGravityScale = 0.f;
	Movement->bRotationFollowsVelocity = true;
	Movement->InitialSpeed = 0.f; // 실제 속도는 ApplyVFXInfo에서 DA 기준으로
	Movement->MaxSpeed = 0.f;     // 0 = 제한 없음
}

void ALB_SkillProjectile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(ALB_SkillProjectile, VFXInfo, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ALB_SkillProjectile, LaunchDirection, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ALB_SkillProjectile, VFXVelocityParamName, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ALB_SkillProjectile, VFXFireRotationOffset, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(ALB_SkillProjectile, bDebugDraw, COND_InitialOnly);
}

void ALB_SkillProjectile::InitProjectile(const ULB_DA_VFXInfo* InVFXInfo, const FLB_DamageType& InHitDamage,
                                         UAbilitySystemComponent* InSourceASC, float InEffectLevel,
                                         float InExtraMultiplier, const FVector& InLaunchDirection)
{
	VFXInfo = InVFXInfo;
	HitDamage = InHitDamage;
	// 히트 이펙트: 노티파이에 지정한 게 없으면 투사체 DA에 짝지어 둔 것
	if (!HitDamage.HitVFX && VFXInfo)
	{
		HitDamage.HitVFX = VFXInfo->HitVFX;
	}
	SourceASCWeak = InSourceASC;
	EffectLevel = InEffectLevel;
	ExtraMultiplier = InExtraMultiplier;
	const FVector SafeDirection = InLaunchDirection.GetSafeNormal();
	LaunchDirection = SafeDirection.IsNearlyZero() ? FVector(1.f, 0.f, 0.f) : SafeDirection;
}

void ALB_SkillProjectile::InitVFXOverrides(FName InVelocityParamName, const FRotator& InFireRotationOffset)
{
	VFXVelocityParamName = InVelocityParamName;
	VFXFireRotationOffset = InFireRotationOffset;
}

void ALB_SkillProjectile::SetDebugDraw(bool bInDebugDraw)
{
	bDebugDraw = bInDebugDraw;
}

bool ALB_SkillProjectile::ShouldDebugDraw() const
{
	return bDebugDraw || CVarLBDebugProjectile.GetValueOnGameThread();
}

void ALB_SkillProjectile::BeginPlay()
{
	Super::BeginPlay();

	// 시전자는 맞지 않게
	if (AActor* OwnerActor = GetOwner())
	{
		Collision->IgnoreActorWhenMoving(OwnerActor, true);
		HitActors.Add(OwnerActor);
	}
	if (APawn* InstigatorPawn = GetInstigator())
	{
		HitActors.Add(InstigatorPawn);
	}

	if (HasAuthority())
	{
		Collision->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnCollisionOverlap);
	}

	// 디버그: 판정 박스 표시 (Shape 컴포넌트는 기본이 게임 중 숨김이라 show collision으로도 안 보임)
	if (ShouldDebugDraw())
	{
		Collision->SetHiddenInGame(false);
		Collision->ShapeColor = FColor::Red;
		Collision->MarkRenderStateDirty();
	}

	ApplyVFXInfo();
}

void ALB_SkillProjectile::OnRep_VFXInfo()
{
	ApplyVFXInfo();
}

void ALB_SkillProjectile::ApplyVFXInfo()
{
	if (bVFXApplied || !VFXInfo)
		return;

	bVFXApplied = true;

	// 이동: 서버/클라 모두 같은 값으로 시뮬레이션 (서버 위치는 ReplicateMovement로 보정)
	const FVector Dir = LaunchDirection;
	SetActorRotation(Dir.Rotation());
	Movement->Velocity = Dir * VFXInfo->Speed;

	// 판정 크기: VFX마다 다르므로 DA 값 사용 (서버 판정 + 클라 디버그 표시 모두 필요해서 연출보다 먼저)
	Collision->SetBoxExtent(VFXInfo->CollisionExtent, true);

	if (HasAuthority())
	{
		SetLifeSpan(VFXInfo->LifeSpan);
	}

	// 연출: 데디케이티드 서버에서는 생략
	if (GetNetMode() == NM_DedicatedServer || !VFXInfo->VFX)
		return;

	// 연출 모양 회전 보정 (노티파이 설정, 액터 회전 = 발사 방향 기준)
	VFXComponent->SetRelativeRotation(VFXFireRotationOffset);
	VFXComponent->SetAsset(VFXInfo->VFX);
	VFXInfo->ApplyParams(VFXComponent);

	// Niagara가 스스로 날아가는 NS: 속도 '배율' 파라미터에 Speed / VFXBaseSpeed를 넣어 판정(액터)과 같은 속도로 움직이게 한다
	// (Ezreal 계열 SlashVelocity는 절대 속도가 아니라 기본 속도에 곱하는 배율)
	// 방향은 NS 자기 축 + VFXFireRotationOffset이 정한다. DA FloatParams보다 나중에 넣으므로 이 값이 우선
	if (!VFXVelocityParamName.IsNone())
	{
		const float VelocityScale = VFXInfo->VFXBaseSpeed > 0.f ? VFXInfo->Speed / VFXInfo->VFXBaseSpeed : 1.f;
		VFXComponent->SetVariableFloat(VFXVelocityParamName, VelocityScale);

		// 이런 NS는 붙어 있는 컴포넌트의 이동 속도(Engine.Owner.Velocity)를 내부 계산에 쓰는 경우가 있어서
		// 움직이는 액터에 붙어 있으면 연출이 깨진다 (Ezreal 계열: Speed > 0이면 안 보임)
		// → 스폰 위치/회전에서 액터와 분리해 월드에 두고, 판정 액터만 같은 속도로 따로 움직인다
		VFXComponent->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	}
	VFXComponent->Activate(true);
}

void ALB_SkillProjectile::OnCollisionOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
                                             UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                             const FHitResult& SweepResult)
{
	if (!HasAuthority() || !IsValid(OtherActor))
		return;

	if (HitActors.Contains(OtherActor))
		return;

	HitActors.Add(OtherActor);

	const FHitResult HitResult = bFromSweep
		                             ? SweepResult
		                             : FHitResult(OtherActor, OtherComp, GetActorLocation(), -GetActorForwardVector());

#if ENABLE_DRAW_DEBUG
	if (ShouldDebugDraw())
	{
		DrawDebugSphere(GetWorld(), HitResult.ImpactPoint, 15.f, 8, FColor::Yellow, false, 1.f);
	}
#endif

	if (TryApplyDamage(OtherActor, HitResult) && !bPierce)
	{
		Destroy();
	}
}

bool ALB_SkillProjectile::TryApplyDamage(AActor* Target, const FHitResult& HitResult)
{
	// 파괴 오브젝트는 GAS 피해 대상이 아니므로 먼저 처리 (평타와 같은 규칙)
	if (ALB_DestructibleProp* Prop = Cast<ALB_DestructibleProp>(Target))
	{
		return Prop->TryBreak(GetInstigator(), HitResult.ImpactPoint, LaunchDirection);
	}

	// GE는 InitProjectile에서 이미 채워져 있으므로 Fallback 없음
	return LBDamageUtility::ApplyHitDamage(SourceASCWeak.Get(), Target, HitDamage, nullptr, EffectLevel,
	                                       ExtraMultiplier, HitResult, this, this, LaunchDirection);
}