// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "Utility/LB_DamageType.h"
#include "LB_MeleeHitboxComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FLB_OnMeleeHit, AActor*, HitActor, const FHitResult&, HitResult,
											   const FLB_DamageType&, HitDamage);

// 판정 구간 하나의 Box 설정.
// SocketName=None: Character 위치 기준, X=공격 방향(AttackDirectionX가 -1이면 반전), Y=깊이, Z=높이
// SocketName 지정: Mesh Socket 기준 상대값
USTRUCT(BlueprintType)
struct FLB_MeleeHitboxSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Hitbox")
	FVector BoxExtent = FVector(50.f, 50.f, 50.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Hitbox")
	FVector RelativeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Hitbox")
	FRotator RelativeRotation = FRotator::ZeroRotator;

	// None이면 Character 축 기준. 지정한 Socket이 Mesh에 없으면 Character 축 기준으로 대체
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Hitbox")
	FName SocketName = NAME_None;

	// 칼이 휘둘러지는 방향 (도, 화면 XZ 평면). 히트 이펙트 회전용이고 판정에는 영향 없음
	// 0 = 앞으로 수평, 90 = 올려베기, -90 = 내려베기, -45 = 앞쪽 아래 대각선, 180 = 뒤로 되돌려 베기
	// 오른쪽을 볼 때 기준으로 적으면 왼쪽 공격에서는 자동으로 좌우 반전
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Hitbox",
		meta = (ClampMin = "-180.0", ClampMax = "180.0", UIMin = "-180.0", UIMax = "180.0", Units = "Degrees"))
	float SwingAngle = 0.f;

	// 히트 이펙트를 더 띄울 각도 목록. 원소 개수만큼 이펙트가 추가된다 (비우면 SwingAngle 하나만)
	// 각도 규칙은 SwingAngle과 같음 (왼쪽 공격 자동 반전). 예: X자 = SwingAngle 45 + 여기에 -45 하나
	// SwingAngle 포함 최대 5개. 전송할 때 1도 단위로 반올림되고 5개를 넘는 값은 무시된다
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Hitbox")
	TArray<float> ExtraSwingAngles;

	// 각도 랜덤 폭 (도). 맞을 때마다 -값 ~ +값 사이에서 하나를 뽑아 모든 각도에 똑같이 더한다 (X자 모양은 유지되고 전체만 기울어짐)
	// 서버가 뽑아서 보내므로 모든 플레이어에게 같은 각도로 보인다. 0이면 랜덤 없음
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Hitbox",
		meta = (ClampMin = "0.0", ClampMax = "180.0", UIMin = "0.0", UIMax = "45.0", Units = "Degrees"))
	float RandomOffsetAngle = 0.f;
};

/**
 * 근접 공격 판정 Box. 기본은 비활성(NoCollision)이며 판정 구간 동안만 Query Overlap을 켠다.
 * Socket 지정 시 Mesh Socket을, 미지정 시 Character 축과 공격 Ability가 전달한 X 공격 방향을 기준으로 배치하며,
 * 명중은 서버에서만 확정해 OnMeleeHit으로 전달한다.
 * Tick을 사용하지 않는다.
 */
UCLASS(ClassGroup = (LB), meta = (BlueprintSpawnableComponent))
class LB_API ULB_MeleeHitboxComponent : public UBoxComponent
{
	GENERATED_BODY()

public:
	ULB_MeleeHitboxComponent();

	// 판정 구간 시작. 명중 목록을 초기화하고 이미 겹쳐 있는 대상도 확인
	UFUNCTION(BlueprintCallable, Category = "LB|Hitbox")
	void BeginHitWindow(const FLB_MeleeHitboxSettings& Settings, const FLB_DamageType& HitDamage);

	// 정상 판정 구간 종료 (NotifyEnd 등)
	UFUNCTION(BlueprintCallable, Category = "LB|Hitbox")
	void EndHitWindow();

	// Montage 중단, Ability 취소 등에서 호출하는 강제 종료. EndHitWindow와 같은 정리 경로 사용
	UFUNCTION(BlueprintCallable, Category = "LB|Hitbox")
	void ForceEndHitWindow();

	UFUNCTION(BlueprintPure, Category = "LB|Hitbox")
	bool IsHitWindowActive() const { return bHitWindowActive; }

	// 공격 Ability가 Montage 시작 전에 호출. 부호만 사용해 +1/-1로 저장하고 0이면 기존 값 유지
	UFUNCTION(BlueprintCallable, Category = "LB|Hitbox")
	void SetAttackDirectionX(float DirectionX);

	UFUNCTION(BlueprintPure, Category = "LB|Hitbox")
	float GetAttackDirectionX() const { return AttackDirectionX; }

	// 현재 판정 구간의 휘두르는 방향 (월드 단위 벡터, 좌우 반전 + 이번 명중의 랜덤 각도 포함)
	UFUNCTION(BlueprintPure, Category = "LB|Hitbox")
	FVector GetSwingDirection() const { return MakeSwingDirection(CurrentSwingAngle + CurrentAngleOffset, AttackDirectionX); }

	// 현재 판정 구간의 추가 히트 이펙트 방향들 (ExtraSwingAngles). 없으면 빈 배열
	UFUNCTION(BlueprintPure, Category = "LB|Hitbox")
	TArray<FVector> GetExtraSwingDirections() const;

	// SwingAngle(도) + 좌우 부호 → XZ 평면 방향. 에디터 미리보기에서도 사용
	static FVector MakeSwingDirection(float SwingAngle, float DirectionX);

	// 서버에서만 브로드캐스트. 한 판정 구간에서 대상당 1회
	UPROPERTY(BlueprintAssignable, Category = "LB|Hitbox")
	FLB_OnMeleeHit OnMeleeHit;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LB|Hitbox|Debug")
	bool bDebugDraw = false;
private:
	bool ShouldDebugDraw() const;
	
	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void TryRegisterHit(AActor* OtherActor, UPrimitiveComponent* OtherComp, const FHitResult* SweepResult);

	void DeactivateHitWindow();

	// SocketName=None 설정을 Character 위치 + 월드 X/Y/Z 축 기준으로 적용. AttackDirectionX가 -1이면 X축 거울 반전
	void ApplyCharacterSpaceSettings(const FLB_MeleeHitboxSettings& Settings);

	// BeginPlay 시점의 부착 대상(Mesh). Socket 변경 시 이 컴포넌트 기준으로 다시 부착
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> DefaultAttachParent;

	// 현재 판정 구간에서 이미 명중 처리한 Actor
	TSet<TWeakObjectPtr<AActor>> HitActors;

	bool bHitWindowActive = false;


	
	// 현재 판정 구간의 피해 설정. 구간 종료 시 기본값으로 초기화
	FLB_DamageType CurrentHitDamage;

	// 현재 판정 구간의 SwingAngle
	float CurrentSwingAngle = 0.f;

	// 현재 판정 구간의 ExtraSwingAngles
	TArray<float> CurrentExtraSwingAngles;

	// 현재 판정 구간의 RandomOffsetAngle
	float CurrentRandomOffsetAngle = 0.f;

	// 이번 명중에서 뽑은 랜덤 각도. 대상마다 TryRegisterHit에서 새로 뽑는다
	float CurrentAngleOffset = 0.f;
	
	
	// Character-space 판정의 X 공격 방향. +1(Right) 또는 -1(Left)
	float AttackDirectionX = 1.f;
};
