#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LB_DA_VFXInfo.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;
class ULB_DA_HitVFXInfo;

/**
 * 투사체/스킬 VFX 한 개의 설정.
 * 팩마다 Niagara User 파라미터 이름이 달라서 이름-값 맵으로 받는다.
 * 키는 "Scale"처럼 User. 접두어 없이 적어도 된다 (UserParameterRedirects가 매칭).
 * 이름이 틀리면 에러 없이 무시되니 값이 안 먹으면 NS의 User Parameters 패널에서 이름부터 확인.
 */
UCLASS(BlueprintType)
class LB_API ULB_DA_VFXInfo : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UNiagaraSystem> VFX;

	/** 예: Scale, Duration */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX|Params")
	TMap<FName, float> FloatParams;

	/** 예: SlashVelocity (Ezreal 계열은 Vector일 가능성이 높음) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX|Params")
	TMap<FName, FVector> VectorParams;

	/** 예: Color01, ColorSlash */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX|Params")
	TMap<FName, FLinearColor> ColorParams;

	/** 이 투사체가 명중했을 때 나올 히트 이펙트. 노티파이의 HitVFX가 비어 있을 때 사용. 둘 다 비우면 이펙트 없음 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX|Hit")
	TObjectPtr<ULB_DA_HitVFXInfo> HitVFX;

	/** 투사체 이동 속도 (cm/s). 0이면 제자리 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX|Projectile", meta = (ClampMin = "0"))
	float Speed = 1500.f;

	/**
	 * 스스로 날아가는 NS 전용: 속도 배율 파라미터(노티파이의 VFXVelocityParamName)가 1일 때 연출이 실제로 날아가는 속도 (cm/s)
	 * 스폰 시 배율 = Speed / VFXBaseSpeed 를 넣어서 연출과 판정이 같은 Speed로 움직인다
	 * 값은 NS의 Add Velocity 모듈에서 속도 배율 파라미터에 곱해지는 숫자의 크기 (예: Ezreal = SlashVelocity x -6000 → 6000)
	 * 0이면 배율 1로 고정 (Speed와 무관하게 연출 기본 속도)
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX|Projectile", meta = (ClampMin = "0"))
	float VFXBaseSpeed = 0.f;

	/**
	 * 판정 박스 크기 (Half Extent, cm). 발사 방향 기준: X = 진행 방향 길이의 절반, Y = 화면 깊이, Z = 높이
	 * 박스는 발사 방향(LaunchPitch 포함)으로 회전한다. VFX Scale을 바꾸면 이 값도 같이 맞출 것
	 * 노티파이 bDebugDrawCollision을 켜고 연출에 맞게 조절
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX|Projectile", meta = (ClampMin = "1"))
	FVector CollisionExtent = FVector(40.f, 40.f, 40.f);

	/** 투사체 수명 (초). 끝나면 액터 파괴 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX|Projectile", meta = (ClampMin = "0.01"))
	float LifeSpan = 1.5f;

	/** 맵에 적힌 값을 Niagara 컴포넌트에 넣는다 */
	void ApplyParams(UNiagaraComponent* Comp) const;
};