#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "LB_AN_SendGameplayEvent.generated.h"

/**
 * 노티파이 프레임에 오너 액터로 GameplayEvent를 보낸다.
 * 실제 처리(투사체 스폰 등)는 WaitGameplayEvent로 기다리는 GA가 한다.
 * 몽타주는 서버/오너/시뮬레이티드 클라 모두에서 재생되지만,
 * GA가 활성 상태인 곳에서만 이벤트가 소비되고 스폰은 GA가 서버에서만 하므로 중복 스폰되지 않는다.
 * 프레임 정확도가 필요하면 노티파이의 Montage Tick Type을 Branching Point로.
 */
UCLASS(meta = (DisplayName = "LB Send Gameplay Event"))
class LB_API ULB_AN_SendGameplayEvent : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
						const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;

	/** 보낼 이벤트 태그 (예: Event.Skill.Fire) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB")
	FGameplayTag EventTag;

	/** Payload.EventMagnitude로 전달. 한 스킬에서 발사 지점을 나눌 때 인덱스로 사용 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB")
	float EventMagnitude = 0.f;
};