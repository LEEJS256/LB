// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "GameplayEffectTypes.h"
#include "Data/LB_MonsterDataAsset.h"
#include "LB_MonsterBase.generated.h"

class UAbilitySystemComponent;
class ULB_AttributeSet;
class ULB_MonsterDataAsset;
class UWidgetComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class ALB_MonsterBase;

// 서버에서 몬스터 Health가 처음 0 이하가 되었을 때 한 번 발행되는 사망 완료 신호
DECLARE_MULTICAST_DELEGATE_OneParam(FLBOnMonsterDefeated, ALB_MonsterBase* /*DefeatedMonster*/);

UCLASS()
class LB_API ALB_MonsterBase : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ALB_MonsterBase();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	ULB_AttributeSet* GetAttributeSet() const { return AttributeSet; }

	// ASC의 State.Death 보유 여부. 서버가 부여하고 TagOnly로 복제되므로 클라이언트에서도 사용 가능
	UFUNCTION(BlueprintPure, Category = "LB|State")
	bool IsDead() const;

	// 서버 전용 사망 완료 신호 구독 API. Client에서는 발행되지 않는다
	FLBOnMonsterDefeated& GetOnMonsterDefeated() { return OnMonsterDefeated; }

	// 서버에서 사망 완료 신호가 이미 발행되었는지 여부
	bool IsDefeatNotified() const { return bDefeatNotified; }

	// 정규화된 인식 설정 사본. MonsterData 누락 시 기본값, 비유한·음수는 보정, 역전 구간은 정렬한다
	UFUNCTION(BlueprintPure, Category = "LB|Awareness")
	FLB_MonsterAwarenessSettings GetAwarenessSettings() const;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 서버 최초 사망 후 Actor 제거까지의 시간(초). 무효·비양수 값은 기본 3초로 처리
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|Death", meta = (ClampMin = "0.01", UIMin = "0.01"))
	float DeathLifetimeSeconds = 3.f;

	// 처치 드롭 기준점: 캡슐 바닥 기준 오프셋(월드)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|Drop")
	FVector DeathDropOffset = FVector(0.f, 0.f, 30.f);

	// 다중 드롭 결과 간 간격(cm). 음수는 0으로 처리
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|Drop", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float DeathDropSpacing = 60.f;

	// 다중 드롭 분산 방향(월드). 횡스크롤 진행축 기준, 무효하면 Y축 사용
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|Drop")
	FVector DeathDropSpreadAxis = FVector(0.f, 1.f, 0.f);

#pragma region Death_Dissolve
	// 사망 디졸브 (ZS 프로젝트 방식 이식). 표시 전용이라 Dedicated Server에서는 실행하지 않는다
	// 디졸브 머티리얼 (ZS: MI_Dissolve_02). ZS와 동일하게 사망 시 모든 슬롯을 이 머티리얼의 MID로 교체한다
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Death|Dissolve")
	TObjectPtr<UMaterialInterface> DissolveMaterial;

	// 0(그대로) → 1(완전히 사라짐)으로 올릴 스칼라 파라미터 이름
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Death|Dissolve")
	FName DissolveParamName = TEXT("DissolveAmount");

	// State.Death 이후 디졸브 시작까지 대기(초). 사망 몽타주가 보이도록 여유를 둔다
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Death|Dissolve", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float DissolveStartDelay = 1.f;

	// 디졸브 진행 시간(초). ZS 기본값 2초
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Death|Dissolve", meta = (ClampMin = "0.01", UIMin = "0.01"))
	float DissolveDuration = 2.f;
#pragma endregion

#pragma region Monster_UI
	UPROPERTY(VisibleAnywhere, Category = "UI")
	TObjectPtr<UWidgetComponent> HPBarComp;
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	float HPBarHideDelay = 3.f;

	FTimerHandle HPBarHideTimer;

	void Set_HPComp();
	void Begin_HPComp();
	void OnHealthChanged(const FOnAttributeChangeData& Data);
	void HideHPBar();
#pragma  endregion

#pragma region AttributeSet
	void ApplyDefaultAttributes(const ULB_MonsterDataAsset* Data);

	// 몬스터 자체 ASC (Owner = Avatar = Monster)
	UPROPERTY(VisibleAnywhere, Category = "LB|GAS")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY()
	TObjectPtr<ULB_AttributeSet> AttributeSet;

	UPROPERTY(EditDefaultsOnly, Category = "LB|GAS")
	TObjectPtr<ULB_MonsterDataAsset> MonsterData;

	
#pragma endregion 
private:
	// 서버 전용, 1회만 실행
	void InitializeMonsterData();

	// 모든 World(Dedicated 포함)에서 Health 변경 구독을 한 번만 연결
	void BindHealthChanged();

	void ApplyMovementSpeed(float Speed);
	void OnSpeedChanged(const FOnAttributeChangeData& Data);
	FDelegateHandle SpeedChangedHandle;
	// 서버의 최초 0 이하 전이만 사망 완료로 발행
	void TryNotifyDefeated(const FOnAttributeChangeData& Data);

	// 서버 전용: 이동·충돌 정리 후 SetLifeSpan으로 제거 예약 (1회)
	void BeginDeathLifecycle();
	// 모든 World: 시체가 로컬 Pawn을 막지 않도록 이동·충돌 비활성화 (멱등)
	void ApplyDeathCollisionLocal();
	float GetResolvedDeathLifetime() const;

	// 서버 전용: 최초 사망 시 한 번만 Loot 추첨 후 DropItem 생성. 실패해도 재추첨하지 않음
	void SpawnDeathLoot();

	// 복제된 State.Death 구독 (표시 측 시체 충돌 해제용)
	void BindDeathTagEvent();
	void UnbindDeathTagEvent();
	void OnDeathTagChanged(const FGameplayTag Tag, int32 NewCount);

	// 모든 비Dedicated World: 디졸브 예약 (멱등)
	void StartDeathDissolveLocal();
	// 메시 슬롯별 MID 생성 후 진행 타이머 시작
	void BeginDeathDissolve();
	// 타이머 콜백: 파라미터 갱신, 끝나면 메시 숨김 (Actor 제거는 서버 LifeSpan이 담당)
	void UpdateDeathDissolve();
	void ClearDeathDissolveTimers();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> DissolveMIDs;

	FTimerHandle DissolveDelayTimer;
	FTimerHandle DissolveUpdateTimer;
	float DissolveStartTime = 0.f;
	bool bDissolveScheduled = false;

	FLBOnMonsterDefeated OnMonsterDefeated;
	FDelegateHandle DeathTagHandle;

	bool bDeathLifecycleStarted = false;
	bool bDeathCollisionApplied = false;
	bool bDeathLootProcessed = false;

	// 서버 전용 Loot 추첨 스트림 (최초 사용 시 시드 생성)
	FRandomStream LootRandom;
	bool bLootRandomInitialized = false;

	bool bStartupApplied = false;
	bool bHealthChangeBound = false;
	bool bApplyingDefaultAttributes = false;
	bool bDefeatNotified = false;
};
