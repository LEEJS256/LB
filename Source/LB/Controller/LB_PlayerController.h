// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/PlayerController.h"
#include "Data/Dungeon/LB_DungeonRoomTypes.h"
#include "Subsystem/LB_CameraSubsystem.h"
#include "LB_PlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
struct FInputActionValue;
class ULB_HUD;
class ULB_DMGFontManager;
class ALB_GameState;
class AGameStateBase;
class ULB_ChatComponent;
/**
 *
 */
UCLASS()
class LB_API ALB_PlayerController : public APlayerController
{
	GENERATED_BODY()
	ALB_PlayerController();

public:
	void CloseInventory();
	void CloseSkillStat();

	// 우측 상단 메뉴 버튼 / 메뉴 창 닫기 버튼에서 호출
	void ToggleGameMenu();
	void CloseGameMenu();

	UFUNCTION(BlueprintCallable, Category = "LB|Component")
	ULB_ChatComponent* Get_ChatComponent() const { return ChatComponent; }
	
	UFUNCTION(BlueprintCallable, Category = "LB|Component")
	class ULB_DMGFontManager* Get_DMGFontMgr() const;

	// ---- Dungeon 전환 ----

	// 소유 Client의 Pending 방 표시 완료 보고. 서버는 검증을 GameState에 위임만 한다.
	UFUNCTION(Server, Reliable)
	void ServerReportDungeonRoomReady(FName InstanceKey, FName RoomId, int32 TransitionSerial);

	// 소유 Client의 안정 상태 Current 방 표시 완료 보고(늦은 합류). 서버는 검증을 GameState에 위임만 한다.
	UFUNCTION(Server, Reliable)
	void ServerReportDungeonCurrentRoomReady(FName InstanceKey, FName RoomId, int32 TransitionSerial);

	// 로컬 카메라 Fade 표현만 담당한다. Pawn 위치는 건드리지 않는다.
	UFUNCTION(Client, Reliable, BlueprintCallable, Category = "Dungeon|Transition")
	void ClientSetDungeonFade(bool bFadeOut, float Duration);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// CountingDown Phase에서 인원/종료 서버 시간이 바뀔 때만 호출된다.
	UFUNCTION(BlueprintImplementableEvent, Category = "LB|Dungeon")
	void OnDungeonCountdownUpdated(int32 NearbyPlayers, int32 RequiredPlayers, int32 TotalPlayers,
	                               double CountdownEndServerTime);

	// CountingDown이 아닌 Phase로 바뀌면 즉시 호출된다.
	UFUNCTION(BlueprintImplementableEvent, Category = "LB|Dungeon")
	void OnDungeonCountdownHidden();

	// Enhanced Input Mapping Context 등록과 Action 바인딩 (로컬 컨트롤러에서만 호출됨)
	virtual void SetupInputComponent() override;

	virtual void BeginPlay() override;
	virtual void OnRep_PlayerState() override; // 클라: PlayerState 도착 시점
	virtual void OnPossess(APawn* InPawn) override; // 서버/호스트

	void OnMoveTriggered(const FInputActionValue& Value);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	TObjectPtr<ULB_DMGFontManager> DamageNumberManager;

	// 카메라 매니저(ULB_CameraSubsystem) 설정: 최대 쉐이크 개수, 휠 줌 범위/속도. SetupInputComponent에서 로컬 컨트롤러만 넘김
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Camera")
	FLB_CameraSettings CameraSettings;

#pragma region INPUT_AREA
	// 에디터에서 생성한 /Game/LB/Input/IMC_Player를 BP_PlayerController Class Defaults에서 연결
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Input")
	TObjectPtr<UInputMappingContext> MoveMappingContext;

	// 에디터에서 생성한 /Game/LB/Input/IA_Move를 BP_PlayerController Class Defaults에서 연결
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Input")
	TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Input")
	TObjectPtr<UInputAction> DashAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Input")
	TObjectPtr<UInputAction> ChatAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Input")
	TObjectPtr<UInputAction> TabChatAction;
	
	UPROPERTY(EditDefaultsOnly, Category="Input")
	TArray<TObjectPtr<UInputAction>> SkillSlotActions; // A S D F (4개)

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TArray<TObjectPtr<UInputAction>> ItemSlotActions; // Num1~4 (4개)

	//스페이스
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Input")
	TObjectPtr<UInputAction> DodgeAction;

	//인벤토리 - I
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Input")
	TObjectPtr<UInputAction> InvenAction;

	//스킬&스탯창 - K
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Input")
	TObjectPtr<UInputAction> SkillInfoAction;


	// 점프- C
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Input")
	TObjectPtr<UInputAction> JumpAction;
	// 평타- X
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Input")
	TObjectPtr<UInputAction> NormalAttackAction;
	// 기본스킬- Z
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Input")
	TObjectPtr<UInputAction> StrongAttackAction;

	// 카메라 줌 - 마우스 휠 (Axis1D)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Input")
	TObjectPtr<UInputAction> ZoomAction;

	// 카메라 좌우 회전 - 마우스 우클릭 홀드 (Digital)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Input")
	TObjectPtr<UInputAction> CameraOrbitAction;

	// 카메라 회전량 - Mouse XY (Axis2D). 우클릭 중일 때만 반영
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Input")
	TObjectPtr<UInputAction> CameraLookAction;

	// 부활 연타 - (예: F) 쓰러졌을 때 내 게이지 / 쓰러진 아군 곁에서 돕기 (Digital, Started마다 1회)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Input")
	TObjectPtr<UInputAction> ReviveAction;

	// 게임 메뉴 (IA_OptionMenu) - F10 / ESC
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LB|Input")
	TObjectPtr<UInputAction> OptionMenuAction;

#pragma endregion

private:
#pragma region UI

	// MyPlayerController.h
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<ULB_HUD> HUDWidgetClass;

	UPROPERTY()
	ULB_HUD* HUDWidget;

	UPROPERTY(VisibleAnywhere, Category = "LB|Component")
	TObjectPtr<ULB_ChatComponent> ChatComponent;

	void InitUI();
	void BindHUD();

	void OpenChat(const FInputActionValue& Value);
	void TabChat(const FInputActionValue& Value);

	UFUNCTION()
	void HandleChatInputToggled(bool bOpen);
#pragma endregion

#pragma  region Action
	void Jump(const FInputActionValue& Value);
	void StopJumping();

	void StartSprint(const FInputActionValue& Value);
	void StopSprint(const FInputActionValue& Value);
	void TurnOn_Inventory(const FInputActionValue& Value);
	void TurnOn_SkillInfo(const FInputActionValue& Value);
	void Dodge(const FInputActionValue& Value);
	void OnNormalAttackStarted(const FInputActionValue& Value);
	void StrongATK(const FInputActionValue& Value);
	void OnZoom(const FInputActionValue& Value);
	void OnCameraOrbitStarted(const FInputActionValue& Value);
	void OnCameraOrbitCompleted(const FInputActionValue& Value);
	void OnCameraLook(const FInputActionValue& Value);
	void OnRevivePressed(const FInputActionValue& Value);
	void OnOptionMenuPressed(const FInputActionValue& Value);

	void OnSkillSlot(int32 Index);
	void OnItemSlot(int32 Index);
	void Set_IATag();

	FGameplayTagContainer SprintTagContainer;
	FGameplayTagContainer DodgeTagContainer;
	FGameplayTagContainer JumpTagContainer;

#pragma endregion


	void RefreshUIInputMode();

	void RefreshTeamHUD();
	FDelegateHandle PlayerArrayChangedHandle;
#pragma region Dungeon
	// GameState 도착 여부와 무관하게 여러 지점에서 호출해도 안전하다(중복 바인딩 없음).
	void TryBindDungeonGameState();
	void UnbindDungeonGameState();
	void HandleGameStateSet(AGameStateBase* NewGameState);

	void HandleLocalPendingRoomReady(FName InstanceKey, FName RoomId, int32 TransitionSerial);
	void ReportRoomReadyOnce(FName InstanceKey, FName RoomId, int32 TransitionSerial);

	void HandleLocalCurrentRoomReady(FName InstanceKey, FName RoomId, int32 TransitionSerial);
	void ReportCurrentRoomReadyOnce(FName InstanceKey, FName RoomId, int32 TransitionSerial);
	void ResetDungeonReportCache();

	UFUNCTION()
	void HandleDungeonTransitionChanged(const FLB_DungeonTransitionSnapshot& Snapshot);

	TWeakObjectPtr<ALB_GameState> BoundDungeonGameState;
	FDelegateHandle LocalPendingRoomReadyHandle;
	FDelegateHandle LocalCurrentRoomReadyHandle;
	FDelegateHandle GameStateSetHandle;

	// 중복 보고 방지.
	FName LastReportedInstanceKey = NAME_None;
	FName LastReportedRoomId = NAME_None;
	int32 LastReportedSerial = INDEX_NONE;

	// 안정 상태 Current 방 중복 보고 방지.
	FName LastReportedCurrentInstanceKey = NAME_None;
	FName LastReportedCurrentRoomId = NAME_None;
	int32 LastReportedCurrentSerial = INDEX_NONE;

	// 카운트다운 표현 상태.
	bool bDungeonCountdownVisible = false;
	int32 LastCountdownNearby = INDEX_NONE;
	int32 LastCountdownRequired = INDEX_NONE;
	int32 LastCountdownTotal = INDEX_NONE;
	double LastCountdownEndTime = -1.0;

	// Fade 표현 상태.
	bool bHasDungeonFadeRequest = false;
	bool bLastDungeonFadeOut = false;
#pragma endregion
};
