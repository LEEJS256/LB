// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Templates/SubclassOf.h"
#include "LB_DamageType.generated.h"

class UGameplayEffect;
class ULB_DA_HitVFXInfo;

/** 피격 리액션 세기. SetByCaller Data.HitReact로 숫자 그대로 전달되므로 값 순서를 바꾸지 말 것 */
UENUM(BlueprintType)
enum class ELB_HitReactType : uint8
{
	None	= 0 UMETA(DisplayName = "None (경직 없음)"),
	Light	= 1 UMETA(DisplayName = "Light (Hit_01~03 랜덤)"),
	Heavy	= 2 UMETA(DisplayName = "Heavy (KnockBack, 날아감)"),
};

/**
 * 판정 하나의 피해 설정. 근접 판정 구간(MeleeHitWindow), 투사체, 범위 판정 등에서 공용으로 사용.
 * 명중 시 공격 GA에 그대로 전달되어 GE 선택 / 배율 / 추가 GE 적용에 쓰인다.
 */
USTRUCT(BlueprintType)
struct FLB_DamageType
{
	GENERATED_BODY()

	// 이 판정에서 쓸 피해 GE. None이면 공격 GA의 DamageEffectClass 사용
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Damage")
	TSubclassOf<UGameplayEffect> DamageEffectClass;


	// 피해 배율. 최종 피해 = max(1, (Attack - Armor) x 배율 x 스킬 레벨 배율)
	// SetByCaller Data.DamageMultiplier로 GE에 전달되고 ULB_ExecCalc_Damage가 계산
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Damage", meta = (ClampMin = "0.0"))
	float DamageMultiplier = 1.f;

	// 피해와 함께 대상에게 적용할 추가 GE (경직, 넉백, 디버프 등)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Damage")
	TArray<TSubclassOf<UGameplayEffect>> AdditionalEffects;

	// 히트스톱 시간(초). 0이면 없음. 명중 순간 맞은 대상과 (근접이면) 때린 캐릭터의 애니메이션만 잠깐 느려진다
	// 월드 시간을 멈추는 게 아니라 각 PC에서 두 캐릭터 Mesh의 애니 속도만 바꾸므로 멀티에서도 다른 플레이어에게 영향 없음
	// 평타 0.05~0.08, 막타/강공격 0.1~0.15 정도에서 시작해 조절
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Damage", meta = (ClampMin = "0.0", ClampMax = "0.5", Units = "s"))
	float HitStopDuration = 0.f;

	// 맞은 쪽 피격 리액션. Light = Hit_01~03 중 랜덤, Heavy = KnockBack_01/04 + 크게 날아감, None = 피해만
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Damage")
	ELB_HitReactType HitReactType = ELB_HitReactType::Light;

	// 명중 시 타격음 (SoundData DT 행). 비우면 Sound.Hit. 무적 대상이면 재생 안 함
	// 서버가 GameplayCue.HitSound(ULB_GCN_HitSound)로 각 클라에 알려서 명중 지점에서 재생
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Damage", meta = (Categories = "Sound.Hit"))
	FGameplayTag HitSoundTag;

	// 명중 시 히트 이펙트. 평타는 휘두른 방향(판정 구간의 SwingAngle), 투사체는 날아간 방향으로 회전한다
	// 투사체는 비워두면 VFXInfo DA의 HitVFX 사용. 무적 대상이면 재생 안 함
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Damage")
	TObjectPtr<ULB_DA_HitVFXInfo> HitVFX;
};
