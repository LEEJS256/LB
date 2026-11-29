// Fill out your copyright notice in the Description page of Project Settings.


#include "LB_Equipment.h"

#include "AbilitySystemComponent.h"
#include "PlayerState/LB_PlayerState.h"
#include "AbilitySystemGlobals.h"
#include "GameplayEffect.h"
#include "NiagaraComponent.h"
#include "Data/LB_DA_Equipment.h"
#include "Net/UnrealNetwork.h"

// Sets default values
ALB_Equipment::ALB_Equipment()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
 
	bReplicates = true;
	// 본에 부착하는 방식이라 위치 복제는 불필요 (부착 정보만 복제됨)
	SetReplicateMovement(false);
 
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// 스켈레탈 메시 컴포넌트 생성 및 생성자 부착
	WeaponSkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponSkeletalMesh"));
	WeaponSkeletalMesh->SetupAttachment(Root);
	WeaponSkeletalMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); // 기본 충돌 끄기

	// 스태틱 메시 컴포넌트 생성 및 부착
	WeaponStaticMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponStaticMesh"));
	WeaponStaticMesh->SetupAttachment(Root);
	WeaponStaticMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	TrailComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("TrailComponent"));
	TrailComponent->SetupAttachment(WeaponStaticMesh, TrailSocketName); // 실제 메시 컴포넌트 변수명으로
	TrailComponent->SetAutoActivate(false);
}

void ALB_Equipment::StartTrail()
{
	if (!TrailComponent->GetAsset())
	{
		return;
	}

	TrailComponent->Activate(true); // Reset: 이전 꼬리랑 이어지는 거 방지
}

void ALB_Equipment::StopTrail()
{
	TrailComponent->Deactivate(); // 스폰만 멈추고 남은 꼬리는 Lifetime 동안 자연스럽게 사라짐
}

// void ALB_Equipment::InitializeEquipment(ULB_DA_Equipment* InItemData)
// {
// 	ItemData = InItemData;
//
// 	// Owner가 설정되어 있고 서버 권한이 있다면 DataAsset의 GE 적용
// 	if (HasAuthority())
// 	{
// 		ApplyGrantedEffects();
// 	}
// }

void ALB_Equipment::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ALB_Equipment, SlotTag);
}

// Called when the game starts or when spawned
void ALB_Equipment::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		ApplyGrantedEffects();
	}

	if (!TrailSystem)
	{
		return;
	}

	TrailComponent->AttachToComponent(WeaponStaticMesh,
	FAttachmentTransformRules::SnapToTargetNotIncludingScale, TrailSocketName);
	
	TrailComponent->SetAsset(TrailSystem);
	TrailComponent->SetVariableLinearColor(TEXT("User.Color"), TrailColor);
	TrailComponent->SetVariableFloat(TEXT("User.RibbonWidth"), TrailWidth);
	TrailComponent->SetVariableFloat(TEXT("User.Lifetime"), TrailLifetime);
}

void ALB_Equipment::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasAuthority())
	{
		RemoveGrantedEffects();
	}
 
	Super::EndPlay(EndPlayReason);
}

void ALB_Equipment::ApplyGrantedEffects()
{
	UAbilitySystemComponent* ASC = GetOwnerASC();
	if (!ASC)
	{
		return;
	}
 
	CachedASC = ASC;

	if (ItemData)
	{
		for (const TSubclassOf<UGameplayEffect>& GEClass : ItemData->Granted_GE)
		{
			if (!GEClass) continue;

			FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
			Context.AddSourceObject(this);

			const FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(GEClass, 1.f, Context);
			if (Spec.IsValid())
			{
				ActiveEffectHandles.Add(ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get()));
			}
		}
	}
	
	// for (const TSubclassOf<UGameplayEffect>& GEClass : Granted_GE)
	// {
	// 	if (!GEClass)
	// 	{
	// 		continue;
	// 	}
 //
	// 	FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
	// 	Context.AddSourceObject(this);
 //
	// 	const FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(GEClass, 1.f, Context);
	// 	if (Spec.IsValid())
	// 	{
	// 		ActiveEffectHandles.Add(ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get()));
	// 	}
	// }
}

void ALB_Equipment::RemoveGrantedEffects()
{
	if (UAbilitySystemComponent* ASC = CachedASC.Get())
	{
		for (const FActiveGameplayEffectHandle& Handle : ActiveEffectHandles)
		{
			ASC->RemoveActiveGameplayEffect(Handle);
		}
	}
 
	ActiveEffectHandles.Reset();
	CachedASC.Reset();
}

UAbilitySystemComponent* ALB_Equipment::GetOwnerASC() const
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return nullptr;
	}
 
	if (UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(OwnerActor))
	{
		return ASC;
	}
 
	// ASC가 PlayerState에 있고 캐릭터가 IAbilitySystemInterface를 구현하지 않은 경우
	if (const APawn* OwnerPawn = Cast<APawn>(OwnerActor))
	{
		return UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(OwnerPawn->GetPlayerState());
	}
 
	return nullptr;
}



