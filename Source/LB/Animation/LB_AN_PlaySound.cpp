// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/LB_AN_PlaySound.h"

#include "Components/SkeletalMeshComponent.h"
#include "Subsystem/LB_SoundSubsystem.h"

void ULB_AN_PlaySound::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
							  const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!MeshComp)
		return;

	// 에디터 애니 프리뷰 / 데디 서버는 서브시스템이 없어서 null
	ULB_SoundSubsystem* SoundSubsystem = ULB_SoundSubsystem::Get(MeshComp);
	if (!SoundSubsystem)
		return;

	const FVector Location = SocketName.IsNone()
		? MeshComp->GetComponentLocation()
		: MeshComp->GetSocketLocation(SocketName);

	SoundSubsystem->PlaySFX(SoundTag, Location, VolumeMultiplier);
}

FString ULB_AN_PlaySound::GetNotifyName_Implementation() const
{
	if (!SoundTag.IsValid())
		return TEXT("Play Sound");

	return FString::Printf(TEXT("Sound: %s"), *SoundTag.ToString());
}
