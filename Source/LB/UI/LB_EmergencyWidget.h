// LB_EmergencyWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LB_EmergencyWidget.generated.h"

class ULB_NeonProgressBar;
class ULB_EmergencyComponent;
class ULB_ReviveSlot;
class UPanelWidget;
class UTextBlock;
class APlayerState;

/**
 * 화면 상단 EMERGENCY 게이지 + 쓰러진 아군 부활 슬롯 목록 (WBP_Emergency, WBP_HUD 안에 배치)
 * - GameState의 ULB_EmergencyComponent를 직접 찾아서 읽는다 (HUD/Controller C++ 수정 불필요)
 * - 아무도 안 쓰러져 있으면 ContentRoot를 접는다 (위젯 자체는 계속 Tick)
 * - 쓰러진 플레이어마다 ReviveSlotClass(WBP_ReviveSlot)를 ReviveSlotBox에 하나씩 만든다
 */
UCLASS()
class LB_API ULB_EmergencyWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** 접고 펼 루트 (Overlay/VerticalBox 등). 없으면 위젯 전체가 항상 보임 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ContentRoot;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_NeonProgressBar> EmergencyBar;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> EmergencyText;

	/** 부활 슬롯이 들어갈 HorizontalBox */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> ReviveSlotBox;

	UPROPERTY(EditAnywhere, Category = "LB|Emergency")
	TSubclassOf<ULB_ReviveSlot> ReviveSlotClass;

	/** true면 쓰러진 사람이 있을 때만 표시 */
	UPROPERTY(EditAnywhere, Category = "LB|Emergency")
	bool bShowOnlyWhenDowned = true;

	UPROPERTY(EditAnywhere, Category = "LB|Emergency")
	FLinearColor NormalColor = FLinearColor(1.f, 0.17f, 0.2f, 1.f);

	/** 이 비율 이하면 DangerColor + OnDangerChanged */
	UPROPERTY(EditAnywhere, Category = "LB|Emergency", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DangerRatio = 0.3f;

	UPROPERTY(EditAnywhere, Category = "LB|Emergency")
	FLinearColor DangerColor = FLinearColor(1.f, 0.f, 0.f, 1.f);

	/** 표시/숨김이 바뀔 때 (BP에서 등장 애니/경고음) */
	UFUNCTION(BlueprintImplementableEvent, Category = "LB|Emergency")
	void OnEmergencyShown(bool bShown);

	/** 쓰러진 인원 변화 (BP에서 깜빡임 속도 등) */
	UFUNCTION(BlueprintImplementableEvent, Category = "LB|Emergency")
	void OnDownedCountChanged(int32 DownedCount);

	UFUNCTION(BlueprintImplementableEvent, Category = "LB|Emergency")
	void OnDangerChanged(bool bDanger);

	UFUNCTION(BlueprintImplementableEvent, Category = "LB|Emergency")
	void OnDepleted();

private:
	ULB_EmergencyComponent* ResolveEmergency();
	void SyncReviveSlots();

	TWeakObjectPtr<ULB_EmergencyComponent> CachedEmergency;

	UPROPERTY(Transient)
	TMap<TObjectPtr<APlayerState>, TObjectPtr<ULB_ReviveSlot>> SlotMap;

	bool bWidgetShown = false;
	bool bWidgetDanger = false;
	bool bDepletedShown = false;
	int32 LastDownedCount = -1;
};
