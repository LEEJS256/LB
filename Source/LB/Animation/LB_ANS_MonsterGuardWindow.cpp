// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/LB_ANS_MonsterGuardWindow.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Components/SkeletalMeshComponent.h"
#include "GAS/GA/LB_GA_MonsterShieldCounter.h"

void ULB_ANS_MonsterGuardWindow::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	// 에디터 미리보기·클라이언트·다른 Ability의 Montage에서는 아무것도 하지 않음
	if (ULB_GA_MonsterShieldCounter* ShieldCounter = FindOwningShieldCounter(MeshComp, Animation))
	{
		ShieldCounter->BeginGuardWindow();
	}
}

void ULB_ANS_MonsterGuardWindow::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	// 중단·취소로 Ability가 먼저 끝났다면 EndAbility가 이미 정리했으므로 찾지 못해도 문제없음
	if (ULB_GA_MonsterShieldCounter* ShieldCounter = FindOwningShieldCounter(MeshComp, Animation))
	{
		ShieldCounter->EndGuardWindow();
	}

	Super::NotifyEnd(MeshComp, Animation, EventReference);
}

FString ULB_ANS_MonsterGuardWindow::GetNotifyName_Implementation() const
{
	return TEXT("Monster Guard Window");
}

ULB_GA_MonsterShieldCounter* ULB_ANS_MonsterGuardWindow::FindOwningShieldCounter(const USkeletalMeshComponent* MeshComp,
	const UAnimSequenceBase* Animation)
{
	AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr;
	if (!Owner || !Owner->HasAuthority() || !Animation)
	{
		return nullptr;
	}

	UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Owner);
	if (!ASC || ASC->GetCurrentMontage() != Animation)
	{
		return nullptr;
	}

	ULB_GA_MonsterShieldCounter* ShieldCounter = Cast<ULB_GA_MonsterShieldCounter>(ASC->GetAnimatingAbility());
	return (ShieldCounter && ShieldCounter->IsActive()) ? ShieldCounter : nullptr;
}
