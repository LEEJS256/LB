// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "GameplayTagContainer.h"
#include "LB_AnimNotifyState_WeaponTrail.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;
class UMeshComponent;
class ALB_Equipment;
/**
 * 무기 트레일 노티파이.
 * - 오너에 붙은 ALB_Equipment 중 SlotTag가 WeaponSlotTag와 일치하는 무기를 찾는다.
 * - 무기 메시의 StartSocket ~ EndSocket 사이로 나이아가라 리본을 그린다.
 * - 나이아가라 User 파라미터: TrailCenter(Position), TrailDir(Vector), RibbonWidth(Float)
 */
UCLASS(meta = (DisplayName = "LB Weapon Trail"))
class LB_API ULB_AnimNotifyState_WeaponTrail : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
		const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;



protected:
	/** 비워두면 양손 전부, Weapon.Dual.Left / Right 지정하면 그 무기만 */
	UPROPERTY(EditAnywhere, Category = "Trail", meta = (Categories = "Weapon"))
	FGameplayTag WeaponSlotTag;
private:
	void ForEachWeapon(USkeletalMeshComponent* MeshComp, TFunctionRef<void(ALB_Equipment*)> Func) const;
	
};
