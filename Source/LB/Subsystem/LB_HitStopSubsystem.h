// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "LB_HitStopSubsystem.generated.h"

class USkeletalMeshComponent;

/**
 * 히트스톱 (명중 순간 짧게 멈칫하는 연출).
 * - 월드 시간(GlobalTimeDilation)이나 액터 시간(CustomTimeDilation)은 건드리지 않는다.
 *   그건 이동(CMC)·타이머까지 느려져서 멀티에서 위치 보정이 생기고 다른 플레이어에게도 영향을 준다.
 * - 대신 지정한 캐릭터 Mesh의 GlobalAnimRateScale만 잠깐 낮췄다가 되돌린다. → 애니(몽타주/루트모션)만 멈칫
 * - 복제 없음. 이 PC에서만 적용된다. 서버는 LBDamageUtility가 직접, 클라는 ULB_GCN_HitStop이 호출한다.
 * - 같은 Mesh에 여러 번 걸리면 누적하지 않고 남은 시간만 더 긴 쪽으로 늘린다.
 */
UCLASS()
class LB_API ULB_HitStopSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static ULB_HitStopSubsystem* Get(const UObject* WorldContextObject);

	/**
	 * Actor의 Mesh 애니메이션을 Duration초 동안 AnimRate 배속으로 재생
	 * @param Actor     ACharacter면 GetMesh(), 아니면 첫 SkeletalMeshComponent. nullptr이면 무시
	 * @param Duration  초. 0 이하면 무시, 최대 0.5초로 자름
	 * @param AnimRate  멈칫하는 동안 애니 배속. 0은 몽타주 블렌드가 끊길 수 있어서 작은 값 권장
	 */
	UFUNCTION(BlueprintCallable, Category = "LB|HitStop")
	void ApplyHitStop(AActor* Actor, float Duration, float AnimRate = 0.05f);

	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FHitStopEntry
	{
		// 히트스톱 걸기 전 원래 배속 (끝나면 이 값으로 복구)
		float OriginalRate = 1.f;
		FTimerHandle TimerHandle;
	};

	void RestoreMesh(TWeakObjectPtr<USkeletalMeshComponent> WeakMesh);

	TMap<TWeakObjectPtr<USkeletalMeshComponent>, FHitStopEntry> Entries;
};
