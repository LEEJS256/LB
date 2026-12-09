// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/LB_GCN_HitStop.h"

#include "GameFramework/Character.h"
#include "Subsystem/LB_HitStopSubsystem.h"

bool ULB_GCN_HitStop::OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const
{
	if (!IsValid(MyTarget))
		return false;

	// 서버는 피해 적용 시점에 이미 걸었음 (리슨 서버에서 Cue가 한 번 더 불려도 중복 적용 안 함)
	if (MyTarget->GetNetMode() != NM_Client)
		return false;

	ULB_HitStopSubsystem* HitStop = ULB_HitStopSubsystem::Get(MyTarget);
	if (!HitStop)
		return false;

	const float Duration = Parameters.RawMagnitude;
	HitStop->ApplyHitStop(MyTarget, Duration);

	// 근접이면 EffectCauser가 공격자 캐릭터 → 같이 멈칫. 투사체는 캐릭터가 아니라서 건너뜀
	if (ACharacter* Attacker = Cast<ACharacter>(Parameters.EffectCauser.Get()))
	{
		HitStop->ApplyHitStop(Attacker, Duration);
	}

	return true;
}
 