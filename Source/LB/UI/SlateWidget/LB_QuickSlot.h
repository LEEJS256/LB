#pragma once

#include "CoreMinimal.h"
#include "LB_SquareBox.h"
#include "Component/LB_QuickSlotComponent.h"
#include "UI/UI_Utility/LB_QuickSlotCooldownStyle.h"
#include "UI/UI_Utility/LB_QuickSlotTextStyle.h"
#include "LB_QuickSlot.generated.h"

class SLB_QuickSlot;
class UMaterialInstanceDynamic;
class UPaperSprite;

/** (내 슬롯 종류, 원본 그룹, 원본 인덱스, 내 인덱스) — 퀵슬롯 칸에 드롭됐을 때 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FLB_OnQuickSlotDropped, ELB_QuickSlotType, DstType, FName, SrcGroup, int32, SrcIndex, int32, DstIndex);

/**
 * 퀵슬롯 한 칸 (UMG). ULB_SquareBox 상속.
 * 보통은 ULB_QuickSlotPanel이 8개를 만들어 관리하므로 직접 배치할 일은 없다.
 * ULB_QuickSlotComponent의 OnSlotChanged를 받아 스스로 갱신하고, 드롭은 OnSlotDropped로 바깥에 알린다.
 * 디자이너에서 자식 위젯을 넣지 말 것.
 */
UCLASS()
class LB_API ULB_QuickSlot : public ULB_SquareBox
{
	GENERATED_BODY()

public:
	
	ULB_QuickSlot(const FObjectInitializer& ObjectInitializer);
	/** 패널이 생성 직후 호출 */
	UFUNCTION(BlueprintCallable, Category = "LB|QuickSlot")
	void Setup(ELB_QuickSlotType InType, int32 InIndex, const FText& InHotkeyText);

	UFUNCTION(BlueprintCallable, Category = "LB|QuickSlot")
	void BindToComponent(ULB_QuickSlotComponent* InComponent);

	UFUNCTION(BlueprintCallable, Category = "LB|QuickSlot")
	void SetTextStyles(const FLB_QuickSlotTextStyle& InHotkeyStyle, const FLB_QuickSlotTextStyle& InCountStyle);

	UFUNCTION(BlueprintCallable, Category = "LB|QuickSlot")
	void SetCooldownPercent(float InPercent);

	/** 쿨타임 머티리얼/숫자/반짝임/코스트 부족 색 설정 */
	UFUNCTION(BlueprintCallable, Category = "LB|QuickSlot")
	void SetCooldownStyle(const FLB_QuickSlotCooldownStyle& InStyle);

	/** 스킬 칸 전용: 컴포넌트에서 남은 쿨타임을 읽어 표시 갱신 (패널이 매 프레임 호출) */
	void UpdateCooldown();

	/** 스킬 칸 전용: 코스트가 부족하면 어둡게 (패널이 일정 간격으로 호출) */
	void UpdateCostState();

	UPROPERTY(BlueprintAssignable, Category = "LB|QuickSlot")
	FLB_OnQuickSlotDropped OnSlotDropped;

	virtual void SynchronizeProperties() override;

protected:
	virtual const ULB_DA_ItemInfo* GetCurrentItemInfo() const override;
	

	virtual TSharedRef<SLB_SquareBox> CreateSquareBox() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|QuickSlot")
	ELB_QuickSlotType SlotType = ELB_QuickSlotType::Item;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|QuickSlot")
	int32 SlotIndex = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|QuickSlot")
	FText HotkeyText;

	/** 단축키 라벨 모양/위치 (기본: 좌상단) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|QuickSlot|Style")
	FLB_QuickSlotTextStyle HotkeyStyle = FLB_QuickSlotTextStyle::HotkeyDefault();
 
	/** 수량 모양/위치 (기본: 우하단) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|QuickSlot|Style")
	FLB_QuickSlotTextStyle CountStyle = FLB_QuickSlotTextStyle::CountDefault();

	/** 쿨타임 / 코스트 부족 표시 (스킬 칸) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|QuickSlot|Style")
	FLB_QuickSlotCooldownStyle CooldownStyle;

	// ---- 사운드 (Sound.UI.*, 비우면 안 남) ----
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|QuickSlot|Sound")
	FGameplayTag HoverSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|QuickSlot|Sound")
	FGameplayTag ClickSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|QuickSlot|Sound")
	FGameplayTag DragSound;

	/** 이 칸에 무언가를 떨궈 등록했을 때 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|QuickSlot|Sound")
	FGameplayTag DropSound;

	/** 우클릭으로 칸을 비웠을 때 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LB|QuickSlot|Sound")
	FGameplayTag ClearSound;

private:
	UFUNCTION()
	void HandleSlotChanged(ELB_QuickSlotType Type, int32 Index);

	UFUNCTION()
	void HandleQuickSlotUpdated(ELB_QuickSlotType InSlotType, int32 InSlotIndex, FName NewItemCode);

	void HandleSlotDropped(FName SrcGroup, int32 SrcIndex, int32 DstIndex);
	void HandleClearRequested();
	void HandleHovered();
	void HandleClicked();
	void HandleDragStarted();

	void RefreshFromComponent();
	void ApplyState();
	void ApplyCooldownStyle();
	void SetCooldownText(const FText& InText);

	// 아이템 코드 → 아이콘/수량/툴팁. 마스터테이블(ULB_GISubsystem_Data) + 인벤토리 연동 지점
	void ResolveItemVisual(FName ItemCode, UPaperSprite*& OutIcon, int32& OutCount, FText& OutInfo) const;
 
	TSharedPtr<SLB_QuickSlot> GetQuickSlotBox() const;

	TWeakObjectPtr<ULB_QuickSlotComponent> Component;

	// Slate 브러시는 UObject를 약하게 들고 있어서 GC 방지용으로 여기서 잡는다
	UPROPERTY(Transient)
	TObjectPtr<UPaperSprite> Icon;

	int32 Count = 0;
	FText InfoText;
	float CooldownPercent = 0.f;

	// ---- 쿨타임 ----
	// 칸마다 진행도가 달라서 MID도 칸마다 하나씩
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CooldownMID;

	FText CooldownText;
	int32 ShownCooldownTenths = 0;	// 지금 표시 중인 숫자 (0.1초 단위). 바뀔 때만 FText를 새로 만든다
	float LastCooldownRemaining = 0.f;
	FName CooldownSkillCode;		// 이 칸이 추적 중인 스킬. 칸의 스킬이 바뀌면 반짝임을 내지 않으려고 기억
	bool bCostLacking = false;
};