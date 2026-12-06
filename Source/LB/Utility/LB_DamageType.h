// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"
#include "LB_DamageType.generated.h"

class UGameplayEffect;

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
};