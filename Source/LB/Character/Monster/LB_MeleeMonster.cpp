// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/Monster/LB_MeleeMonster.h"
#include "Component/LB_MeleeHitboxComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GAS/GA/LB_GA_MonsterMeleeAttack.h"
#include "LB.h"
#include "Net/UnrealNetwork.h"
#include "Utility/LB_NativeGameplayTag.h"
#include "Utility/LB_TeamTagUtility.h"

ALB_MeleeMonster::ALB_MeleeMonster()
{
	// Socket 기준 판정을 위해 Mesh에 부착. SocketName=None 판정은 컴포넌트가 Character 축 기준으로 처리
	MeleeHitbox = CreateDefaultSubobject<ULB_MeleeHitboxComponent>(TEXT("MeleeHitbox"));
	MeleeHitbox->SetupAttachment(GetMesh());

	// 좌우는 CombatDirectionX의 Mesh 반전만으로 표현. AIController 이동·Focus가 Actor를 돌리면 반전과 겹쳐 모션 방향이 틀어짐
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->bUseControllerDesiredRotation = false;
}

void ALB_MeleeMonster::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ALB_MeleeMonster, CombatDirectionX);
}

void ALB_MeleeMonster::BeginPlay()
{
	// 이동과 타격은 월드 X축 기준이다. 스폰 지점의 Yaw가 Mesh의 좌우 반전에 중복 적용되지 않게 한다.
	if (HasAuthority())
	{
		FRotator Rotation = GetActorRotation();
		Rotation.Yaw = 0.f;
		SetActorRotation(Rotation, ETeleportType::TeleportPhysics);
	}

	Super::BeginPlay();

	// OnRep가 먼저 와도 Mesh 회전은 캐시 전까지 적용하지 않으므로 여기서 읽는 값이 초기 회전. 이후 현재 복제값을 다시 적용
	if (!bBaseMeshRotationCached && GetMesh())
	{
		BaseMeshRelativeRotation = GetMesh()->GetRelativeRotation();
		bBaseMeshRotationCached = true;
	}

	ApplyCombatDirectionToHitbox();
	ApplyCombatFacingToMesh();
}

void ALB_MeleeMonster::OnRep_CombatDirectionX()
{
	ApplyCombatDirectionToHitbox();
	ApplyCombatFacingToMesh();
}

void ALB_MeleeMonster::ApplyCombatFacingToMesh()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!bBaseMeshRotationCached || !MeshComp)
	{
		return;
	}

	// 항상 캐시한 초기 회전에서 계산해 반복 전환 시 누적되지 않음
	FRotator TargetRotation = BaseMeshRelativeRotation;
	if (CombatDirectionX < 0)
	{
		TargetRotation.Yaw += 180.f;
	}

	MeshComp->SetRelativeRotation(TargetRotation);

	// 비로컬 인스턴스의 네트워크 스무딩이 ACharacter::BaseRotationOffset으로 Mesh 회전을 되돌리지 않도록 현재 방향을 기준으로 갱신
	CacheInitialMeshOffset(MeshComp->GetRelativeLocation(), TargetRotation);
}

void ALB_MeleeMonster::ApplyCombatDirectionToHitbox()
{
	if (MeleeHitbox)
	{
		MeleeHitbox->SetAttackDirectionX(static_cast<float>(CombatDirectionX));
	}
}

void ALB_MeleeMonster::SetCombatFacingFromTarget(AActor* TargetActor)
{
	if (!HasAuthority() || IsDead() || !IsValid(TargetActor) || TargetActor == this || !MeleeHitbox)
	{
		return;
	}

	const float DeltaX = TargetActor->GetActorLocation().X - GetActorLocation().X;
	if (FMath::IsNearlyZero(DeltaX))
	{
		return;
	}

	const int8 NewDirectionX = DeltaX > 0.f ? 1 : -1;
	if (NewDirectionX == CombatDirectionX)
	{
		return;
	}

	CombatDirectionX = NewDirectionX;
	ApplyCombatDirectionToHitbox();
	ApplyCombatFacingToMesh();
}

float ALB_MeleeMonster::GetCombatDirectionX() const
{
	return static_cast<float>(CombatDirectionX);
}

bool ALB_MeleeMonster::CanAttackTarget(AActor* TargetActor) const
{
	if (!HasAuthority() || IsDead() || !IsValid(TargetActor) || TargetActor == this)
	{
		return false;
	}

	const UAbilitySystemComponent* SourceASC = GetAbilitySystemComponent();
	const UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(TargetActor);
	if (!SourceASC || !TargetASC)
	{
		return false;
	}

	// 양측 Team 태그가 있고 서로 달라야 적대. Team 태그가 없는 대상은 공격하지 않음
	const FGameplayTag SourceTeam = LBTeamTagUtility::FindTeamTag(SourceASC);
	const FGameplayTag TargetTeam = LBTeamTagUtility::FindTeamTag(TargetASC);
	if (!SourceTeam.IsValid() || !TargetTeam.IsValid() || SourceTeam == TargetTeam)
	{
		return false;
	}

	if (TargetASC->HasMatchingGameplayTag(TAG_State_Death) || SourceASC->HasMatchingGameplayTag(TAG_State_Action_Attacking))
	{
		return false;
	}

	return true;
}

bool ALB_MeleeMonster::RequestMeleeAttack(AActor* TargetActor)
{
	if (!CanAttackTarget(TargetActor))
	{
		return false;
	}

	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponent();
	const FGameplayAbilitySpecHandle Handle = FindMeleeAttackSpecHandle();
	if (!SourceASC || !Handle.IsValid())
	{
		return false;
	}

	// Ability는 활성화 시점의 Hitbox 방향(CombatDirectionX 적용값)을 그대로 사용하므로 활성화 전에 확정
	SetCombatFacingFromTarget(TargetActor);
	return SourceASC->TryActivateAbility(Handle, false);
}

FGameplayAbilitySpecHandle ALB_MeleeMonster::FindAttackSkillSpecHandle(const FLB_MonsterAttackSkillEntry& Entry) const
{
	const UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (!ASC || !Entry.AbilityClass)
	{
		return FGameplayAbilitySpecHandle();
	}

	FGameplayAbilitySpecHandle FoundHandle;
	int32 MatchCount = 0;
	for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
	{
		// 하위 클래스가 아닌 정확한 클래스만 일치로 본다
		if (Spec.Ability && Spec.Ability->GetClass() == Entry.AbilityClass.Get())
		{
			FoundHandle = Spec.Handle;
			++MatchCount;
		}
	}

	if (MatchCount != 1)
	{
		if (MatchCount > 1)
		{
			UE_LOG(LogLB, Warning, TEXT("%s: 전용 스킬 %s Spec이 %d개 부여되어 후보에서 제외합니다."), *GetName(), *GetNameSafe(Entry.AbilityClass.Get()), MatchCount);
		}
		return FGameplayAbilitySpecHandle();
	}

	// 기본공격 Spec은 전용 스킬로 취급하지 않음
	const UGameplayAbility* AbilityCDO = Entry.AbilityClass->GetDefaultObject<UGameplayAbility>();
	if (AbilityCDO && AbilityCDO->GetAssetTags().HasTagExact(TAG_Ability_Monster_Attack_Melee))
	{
		return FGameplayAbilitySpecHandle();
	}

	return FoundHandle;
}

bool ALB_MeleeMonster::IsTargetInSkillRange(const AActor* TargetActor, const FVector& MaxAxisDistance) const
{
	if (!IsValid(TargetActor) || MaxAxisDistance.ContainsNaN()
		|| !FMath::IsFinite(MaxAxisDistance.X) || !FMath::IsFinite(MaxAxisDistance.Y) || !FMath::IsFinite(MaxAxisDistance.Z)
		|| MaxAxisDistance.X < 0.f || MaxAxisDistance.Y < 0.f || MaxAxisDistance.Z < 0.f)
	{
		return false;
	}

	const FVector Delta = (TargetActor->GetActorLocation() - GetActorLocation()).GetAbs();
	return Delta.X <= MaxAxisDistance.X && Delta.Y <= MaxAxisDistance.Y && Delta.Z <= MaxAxisDistance.Z;
}

bool ALB_MeleeMonster::CanActivateSpec(const FGameplayAbilitySpecHandle& Handle) const
{
	const UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (!ASC || !Handle.IsValid())
	{
		return false;
	}

	const FGameplayAbilitySpec* Spec = ASC->FindAbilitySpecFromHandle(Handle);
	if (!Spec || !Spec->Ability || Spec->IsActive())
	{
		return false;
	}

	// 쿨타임·Cost·차단 태그 등은 Ability 자체 조건으로 확인
	return Spec->Ability->CanActivateAbility(Handle, ASC->AbilityActorInfo.Get());
}

void ALB_MeleeMonster::CollectAttackSkillCandidates(AActor* TargetActor, TArray<FGameplayAbilitySpecHandle>& OutHandles) const
{
	OutHandles.Reset();

	if (!MonsterData || MonsterData->AttackSkills.IsEmpty() || !CanAttackTarget(TargetActor))
	{
		return;
	}

	for (const FLB_MonsterAttackSkillEntry& Entry : MonsterData->AttackSkills)
	{
		const FGameplayAbilitySpecHandle Handle = FindAttackSkillSpecHandle(Entry);
		if (!Handle.IsValid() || OutHandles.Contains(Handle))
		{
			continue;
		}

		if (!IsTargetInSkillRange(TargetActor, Entry.MaxAxisDistance) || !CanActivateSpec(Handle))
		{
			continue;
		}

		OutHandles.Add(Handle);
	}
}

bool ALB_MeleeMonster::RequestAttackAbility(AActor* TargetActor, FGameplayAbilitySpecHandle SpecHandle)
{
	if (!SpecHandle.IsValid() || !CanAttackTarget(TargetActor))
	{
		return false;
	}

	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponent();
	if (!SourceASC)
	{
		return false;
	}

	// 설정된 전용 스킬이면 해당 항목의 범위를 다시 확인. 같은 Spec을 가리키는 항목 중 하나라도 범위 안이면 승인
	bool bIsConfiguredSkill = false;
	bool bSkillInRange = false;
	if (MonsterData)
	{
		for (const FLB_MonsterAttackSkillEntry& Entry : MonsterData->AttackSkills)
		{
			if (FindAttackSkillSpecHandle(Entry) == SpecHandle)
			{
				bIsConfiguredSkill = true;
				if (IsTargetInSkillRange(TargetActor, Entry.MaxAxisDistance))
				{
					bSkillInRange = true;
					break;
				}
			}
		}
	}

	if (bIsConfiguredSkill)
	{
		if (!bSkillInRange)
		{
			return false;
		}
	}
	else if (SpecHandle != FindMeleeAttackSpecHandle())
	{
		// 기본공격도 설정된 전용 스킬도 아닌 Spec은 거부
		return false;
	}

	if (!CanActivateSpec(SpecHandle))
	{
		return false;
	}

	// Ability는 활성화 시점의 Hitbox 방향(CombatDirectionX 적용값)을 그대로 사용하므로 활성화 전에 확정
	SetCombatFacingFromTarget(TargetActor);
	return SourceASC->TryActivateAbility(SpecHandle, false);
}

FGameplayAbilitySpecHandle ALB_MeleeMonster::FindMeleeAttackSpecHandle() const
{
	const UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (!ASC)
	{
		return FGameplayAbilitySpecHandle();
	}

	FGameplayAbilitySpecHandle FoundHandle;
	int32 MatchCount = 0;
	for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
	{
		if (Spec.Ability && Spec.Ability->IsA<ULB_GA_MonsterMeleeAttack>() && Spec.Ability->GetAssetTags().HasTagExact(TAG_Ability_Monster_Attack_Melee))
		{
			FoundHandle = Spec.Handle;
			++MatchCount;
		}
	}

	if (MatchCount != 1)
	{
		UE_LOG(LogLB, Warning, TEXT("%s: Ability.Monster.Attack.Melee 몬스터 근접 공격 Spec이 %d개입니다. 정확히 1개가 부여되어야 합니다."), *GetName(), MatchCount);
		return FGameplayAbilitySpecHandle();
	}

	return FoundHandle;
}
