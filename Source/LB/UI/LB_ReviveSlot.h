// LB_ReviveSlot.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LB_ReviveSlot.generated.h"

class APlayerState;
class ULB_NeonProgressBar;
class ULB_ReviveComponent;
class UImage;
class UTextBlock;
class UMaterialInstanceDynamic;

/** 슬롯을 보는 로컬 플레이어 입장 */
UENUM(BlueprintType)
enum class ELB_ReviveSlotRole : uint8
{
	Self,		// 쓰러진 게 나 → "연타!"
	CanAssist,	// 내가 곁에 있음 → "[키] 연타로 부활 돕기"
	Assisting,	// 내가 이 사람을 돕는 중
	Far,		// 멀리 있음 → "곁으로 가세요"
	Locked		// EMERGENCY 고갈로 부활 불가
};

/**
 * 쓰러진 플레이어 1명의 부활 표시 (WBP_ReviveSlot). 레퍼런스 이미지의 초상화 + >> << 화살표 부분
 * - 진행도: ReviveBar(Neon) 또는 ProgressRing(MID 파라미터) 중 있는 것
 * - 연타가 들어와 진행도가 오르면 OnMashPulse → BP에서 화살표 >> << 펄스 애니
 * - 초상화는 OnSetupPortrait에서 BP가 지정 (캐릭터별 이미지 데이터가 아직 없음)
 */
UCLASS()
class LB_API ULB_ReviveSlot : public UUserWidget
{
	GENERATED_BODY()

public:
	void InitSlot(APlayerState* InPlayerState);

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Portrait;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<ULB_NeonProgressBar> ReviveBar;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ProgressRing;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> HintText;

	UPROPERTY(EditAnywhere, Category = "LB|Revive")
	FName RingPercentParam = TEXT("Percent");

	UPROPERTY(EditAnywhere, Category = "LB|Revive")
	FText HintSelf = NSLOCTEXT("LB", "ReviveHintSelf", "연타!");

	UPROPERTY(EditAnywhere, Category = "LB|Revive")
	FText HintCanAssist = NSLOCTEXT("LB", "ReviveHintAssist", "연타로 부활 돕기");

	UPROPERTY(EditAnywhere, Category = "LB|Revive")
	FText HintAssisting = NSLOCTEXT("LB", "ReviveHintAssisting", "연타!");

	UPROPERTY(EditAnywhere, Category = "LB|Revive")
	FText HintFar = NSLOCTEXT("LB", "ReviveHintFar", "곁으로 가서 도와주세요");

	UPROPERTY(EditAnywhere, Category = "LB|Revive")
	FText HintLocked = NSLOCTEXT("LB", "ReviveHintLocked", "부활 불가");

	UFUNCTION(BlueprintImplementableEvent, Category = "LB|Revive")
	void OnSetupPortrait(APlayerState* InPlayerState);

	/** 진행도가 올랐을 때마다 (화살표 펄스 / 효과음) */
	UFUNCTION(BlueprintImplementableEvent, Category = "LB|Revive")
	void OnMashPulse(float Progress, int32 HelperCount);

	UFUNCTION(BlueprintImplementableEvent, Category = "LB|Revive")
	void OnRoleChanged(ELB_ReviveSlotRole NewRole);

private:
	ELB_ReviveSlotRole ComputeRole(const ULB_ReviveComponent* TargetRevive) const;

	TWeakObjectPtr<APlayerState> TargetPS;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RingMID;

	float LastProgress = 0.f;
	ELB_ReviveSlotRole CurrentRole = ELB_ReviveSlotRole::Far;
	bool bRoleInitialized = false;
};
