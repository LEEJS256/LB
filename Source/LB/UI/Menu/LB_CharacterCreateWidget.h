// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Utility/Save/LB_SaveTypes.h"
#include "LB_CharacterCreateWidget.generated.h"

class UEditableTextBox;
class UImage;
class UPanelWidget;
class UTextBlock;
class UWidgetSwitcher;
class ULB_AppearancePageWidget;
class ULB_Button;
class ULB_ClassListEntryWidget;
class ULB_ClassStatRowWidget;
class ULB_DA_ClassInfo;
class ULB_DA_ClassRegistry;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLB_OnCharacterCreated, int32, SlotIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLB_OnCharacterCreateCanceled);

/** PageSwitcher 자식 순서 */
UENUM(BlueprintType)
enum class ELB_CharacterCreatePage : uint8
{
	Class,		// ① 유형 선택
	Appearance,	// ② 외형 (프리뷰 + 슬라이더)
	Name		// ③ 이름 + 중복 확인 → 생성
};

/**
 * 캐릭터 생성 화면 (WBP_CharacterCreate).
 * 흐름: ① 유형 → ② 외형 → ③ 이름(중복 확인) → 생성 = 세이브 슬롯에 기록 + 현재 캐릭터로 선택.
 * - 생성에 성공하면 OnCharacterCreated, 첫 페이지에서 뒤로 가면 OnCanceled.
 *   맵 이동은 이 위젯이 하지 않고 메인 메뉴가 받아서 한다.
 * - 유형 목록은 ClassRegistry(DA_ClassRegistry)에서 읽어 ClassList에 EntryWidgetClass로 채운다.
 * - 모션 영상은 BP_OnPreviewClassChanged에서 WBP가 MediaPlayer로 튼다.
 * - Esc = 이전 페이지.
 */
UCLASS()
class LB_API ULB_CharacterCreateWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "LB|CharacterCreate")
	FLB_OnCharacterCreated OnCharacterCreated;

	UPROPERTY(BlueprintAssignable, Category = "LB|CharacterCreate")
	FLB_OnCharacterCreateCanceled OnCanceled;

	/** 처음 상태(① 유형 선택, 첫 선택 가능 유형)로 되돌리고 연다 */
	UFUNCTION(BlueprintCallable, Category = "LB|CharacterCreate")
	void OpenFlow();

	UFUNCTION(BlueprintPure, Category = "LB|CharacterCreate")
	ULB_DA_ClassInfo* GetSelectedClass() const { return SelectedClass; }

	/** 외형 페이지를 열기 전에 시작값을 바꿀 때 쓴다 */
	UFUNCTION(BlueprintCallable, Category = "LB|CharacterCreate")
	void SetAppearance(const FLB_AppearanceData& InAppearance) { Appearance = InAppearance; }

	UFUNCTION(BlueprintPure, Category = "LB|CharacterCreate")
	FLB_AppearanceData GetAppearance() const { return Appearance; }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/** 오른쪽 영상 교체용. PreviewMedia를 MediaPlayer에 열어서 재생 */
	UFUNCTION(BlueprintImplementableEvent, Category = "LB|CharacterCreate")
	void BP_OnPreviewClassChanged(ULB_DA_ClassInfo* ClassInfo);

	/** 페이지가 바뀔 때 (BP 연출용, 외형 페이지에서 프리뷰 켜기 등) */
	UFUNCTION(BlueprintImplementableEvent, Category = "LB|CharacterCreate")
	void BP_OnPageChanged(ELB_CharacterCreatePage NewPage);

	// ---- 버튼 ----
	UFUNCTION()
	void HandleClassNextClicked();

	UFUNCTION()
	void HandleClassBackClicked();

	UFUNCTION()
	void HandleAppearanceNextClicked();

	UFUNCTION()
	void HandleAppearanceBackClicked();

	UFUNCTION()
	void HandleCheckNameClicked();

	UFUNCTION()
	void HandleCreateClicked();

	UFUNCTION()
	void HandleNameBackClicked();

	UFUNCTION()
	void HandleNameTextChanged(const FText& Text);

	UFUNCTION()
	void HandleNameTextCommitted(const FText& Text, ETextCommit::Type CommitMethod);

	// ---- 설정 (WBP Class Defaults) ----
	UPROPERTY(EditDefaultsOnly, Category = "LB|CharacterCreate")
	TObjectPtr<ULB_DA_ClassRegistry> ClassRegistry;

	UPROPERTY(EditDefaultsOnly, Category = "LB|CharacterCreate")
	TSubclassOf<ULB_ClassListEntryWidget> EntryWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "LB|CharacterCreate")
	FSlateColor OkMessageColor = FSlateColor(FLinearColor(0.f, 0.898f, 1.f));

	UPROPERTY(EditDefaultsOnly, Category = "LB|CharacterCreate")
	FSlateColor ErrorMessageColor = FSlateColor(FLinearColor(1.f, 0.3f, 0.35f));

	/** 특징 한 줄 위젯 (WBP_ClassStatRow, 네온 바) */
	UPROPERTY(EditDefaultsOnly, Category = "LB|CharacterCreate")
	TSubclassOf<ULB_ClassStatRowWidget> StatRowClass;

	/** 특징 막대 최대 칸 */
	UPROPERTY(EditDefaultsOnly, Category = "LB|CharacterCreate", meta = (ClampMin = "1"))
	int32 StatMaxValue = 5;

	// ---- 공통 ----
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> PageSwitcher;

	// ---- ① 유형 ----
	/** ScrollBox 권장 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> ClassList;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_ClassName;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_ClassWeapon;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_ClassDesc;

	/** 특징 줄을 쌓을 곳 (VerticalBox). 있으면 StatRowClass로 네온 바를 만든다 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> StatList;

	/** StatList가 없을 때만 쓰는 글자 막대 (공격  ■■■■□) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_ClassStats;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_ClassIcon;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_Button> Btn_ClassNext;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_Button> Btn_ClassBack;

	// ---- ② 외형 ----
	/** WBP_AppearancePage. 없으면 기본 외형으로 넘어간다 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<ULB_AppearancePageWidget> AppearancePage;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_Button> Btn_AppearanceNext;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_Button> Btn_AppearanceBack;

	// ---- ③ 이름 ----
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableTextBox> Input_Name;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_NameMessage;

	/** "단검 도적 · 기본 외형" 같은 선택 요약 (없어도 됨) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_Summary;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_Button> Btn_CheckName;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_Button> Btn_Create;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<ULB_Button> Btn_NameBack;

private:
	void GoToPage(ELB_CharacterCreatePage NewPage);
	ELB_CharacterCreatePage GetCurrentPage() const;
	void GoBack();

	void BuildClassList();
	/** 목록 클릭용 (클릭 소리 남) */
	void SelectClass(ULB_DA_ClassInfo* ClassInfo);
	void SelectClassInternal(ULB_DA_ClassInfo* ClassInfo, bool bPlayClickSound);
	void RefreshClassDetail();
	FText MakeStatText(const ULB_DA_ClassInfo& Info) const;
	void RefreshStatList(const ULB_DA_ClassInfo* Info);

	void ResetNamePage();
	void SetNameMessage(const FText& Message, bool bError);
	void RefreshCreateButton();
	bool CheckName();
	void TryCreate();
	static FText GetCreateResultText(ELB_CreateCharacterResult Result);

	void PlayUISound(const FGameplayTag& SoundTag) const;

	UPROPERTY()
	TArray<TObjectPtr<ULB_ClassListEntryWidget>> ClassEntries;

	/** 특징 줄 재사용 풀 (유형마다 줄 수가 달라도 새로 만들지 않게) */
	UPROPERTY()
	TArray<TObjectPtr<ULB_ClassStatRowWidget>> StatRows;

	UPROPERTY()
	TObjectPtr<ULB_DA_ClassInfo> SelectedClass;

	FLB_AppearanceData Appearance;

	/** 중복 확인을 통과한 이름. 입력이 바뀌면 비운다 */
	FString CheckedName;

	/** 생성 요청 후 중복 클릭 방지 */
	bool bCreating = false;
};
