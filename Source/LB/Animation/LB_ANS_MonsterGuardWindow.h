// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "LB_ANS_MonsterGuardWindow.generated.h"

class ULB_GA_MonsterShieldCounter;

/**
 * 방패 반격 준비 자세 구간. 메시 Owner ASC의 현재 Montage를 재생 중인 활성 ULB_GA_MonsterShieldCounter에
 * Begin/End를 전달한다. Notify 에셋은 공유되므로 개체별 상태를 저장하지 않는다.
 * 밀치기 판정은 이 구간이 끝난 뒤 배치한 기존 MeleeHitWindow Notify가 담당한다.
 */
UCLASS(meta = (DisplayName = "LB Monster Guard Window"))
class LB_API ULB_ANS_MonsterGuardWindow : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
		const FAnimNotifyEventReference& EventReference) override;

	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;

private:
	// 서버에서 Animation이 Owner ASC의 현재 Montage이고 그 소유 Ability가 활성 ShieldCounter일 때만 반환
	static ULB_GA_MonsterShieldCounter* FindOwningShieldCounter(const USkeletalMeshComponent* MeshComp, const UAnimSequenceBase* Animation);
};
