// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LB_DA_HitVFXInfo.generated.h"

class UNiagaraSystem;

/** 히트 이펙트를 어디에 띄울지 */
UENUM(BlueprintType)
enum class ELB_HitVFXLocation : uint8
{
	TargetCenter	UMETA(DisplayName = "Target Center (맞은 대상 중심)"),
	ImpactPoint		UMETA(DisplayName = "Impact Point (판정이 닿은 지점)"),
};

/**
 * 히트 이펙트 한 개의 설정. 투사체/평타 공용.
 * - 투사체: ULB_DA_VFXInfo의 HitVFX에 지정 (투사체와 짝)
 * - 평타: LB Melee Hit Window 노티파이의 HitVFX에 지정
 * 서버가 명중을 확정하면 GameplayCue.HitSound에 이 DA와 타격 방향을 실어 보내고, 각 클라의 ULB_GCN_HitSound가 재생한다.
 * 이펙트의 X축이 타격 방향(평타 = 휘두른 방향, 투사체 = 날아간 방향)을 향하도록 회전한다.
 */
UCLASS(BlueprintType)
class LB_API ULB_DA_HitVFXInfo : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** 한 번 재생하고 끝나는 NS만 넣을 것. 루프 NS를 넣으면 맞을 때마다 쌓인다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HitVFX")
	TObjectPtr<UNiagaraSystem> VFX;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HitVFX")
	FVector Scale = FVector::OneVector;

	/** NS마다 만들어진 축이 달라서 넣는 보정. 베인 자국이 휘두른 방향과 직각으로 나오면 Pitch 90, 화면에 옆면만 보이면 Roll 90부터 시도 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HitVFX")
	FRotator RotationOffset = FRotator::ZeroRotator;

	/**
	 * 카메라를 바라보는 스프라이트로 베인 선을 그리는 NS 전용 (예: NS_Impact_Slash_01).
	 * 이런 NS는 컴포넌트를 돌려도 선이 돌지 않으므로, NS에 만든 각도(float, 도) User 파라미터 이름을 적으면 타격 각도를 넣어 준다.
	 * 메시로 만든 NS는 None (RotationOffset으로 맞춤)
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HitVFX|Sprite Angle")
	FName AngleParamName;

	/** 선이 반대로 기울면 켠다 (올려베기인데 내려베기로 보일 때) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HitVFX|Sprite Angle")
	bool bInvertAngle = false;

	/** 각도에 더할 보정 (도). 텍스처의 선이 세로로 그려져 있으면 90 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HitVFX|Sprite Angle", meta = (Units = "Degrees"))
	float AngleOffset = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HitVFX")
	ELB_HitVFXLocation SpawnPoint = ELB_HitVFXLocation::TargetCenter;

	/** 위치 보정 (월드 축). Y = 화면 깊이(몸에 파묻히면 카메라 쪽으로), Z = 높이 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HitVFX")
	FVector LocationOffset = FVector::ZeroVector;

	/** Niagara User 파라미터. 이름이 틀리면 에러 없이 무시된다 (ULB_DA_VFXInfo와 같은 규칙) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HitVFX|Params")
	TMap<FName, float> FloatParams;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HitVFX|Params")
	TMap<FName, FLinearColor> ColorParams;

	/**
	 * 이펙트 재생 (로컬). 데디케이티드 서버에서는 아무것도 하지 않는다
	 * @param Target       맞은 대상
	 * @param ImpactPoint  판정이 닿은 지점
	 * @param HitDirection 타격 방향 (월드). 0이면 오른쪽
	 */
	void SpawnHitVFX(const AActor* Target, const FVector& ImpactPoint, const FVector& HitDirection) const;
};
