// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectTypes.h"
#include "AbilitySystemInterface.h"
#include "ActiveGameplayEffectHandle.h"
#include "Utility/LB_NativeGameplayTag.h"
#include "GameFramework/PlayerState.h"
#include "Utility/Save/LB_SaveTypes.h"
#include "LB_PlayerState.generated.h"


class UAbilitySystemComponent;
class ULB_InventoryComponent;
class ULB_QuickSlotComponent;
class ULB_SkillComponent;
class ULB_ReviveComponent;
class UAttributeSet;
class ULB_AttributeSet;
class ULB_PlayerDataAsset;
class ULB_DA_ClassRegistry;
class UGameplayEffect;
/**
 * 
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLB_OnPlayerInventoryUpdated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FLB_OnPlayerQuickSlotUpdated, ELB_QuickSlotType, SlotType, int32, SlotIndex, FName, NewItemCode);

UCLASS()
class LB_API ALB_PlayerState : public APlayerState , public IAbilitySystemInterface
{
	GENERATED_BODY()
public:
	ALB_PlayerState();

	void GrantDefaultItems(const ULB_PlayerDataAsset* Data);
#pragma region component
	UPROPERTY(BlueprintAssignable, Category = "LB|Component")
	FLB_OnPlayerInventoryUpdated OnInventoryUpdated;
	
	virtual void PostInitializeComponents() override;
	
	UFUNCTION(BlueprintCallable, Category = "LB|Component")
	virtual ULB_InventoryComponent* Get_InventoryComponent() const;

	UPROPERTY(VisibleAnywhere, Category = "LB|Component")
	TObjectPtr<ULB_InventoryComponent> InventoryComponent;

	UPROPERTY(BlueprintAssignable, Category = "LB|Component")
	FLB_OnPlayerQuickSlotUpdated OnQuickSlotUpdated;

	
	UFUNCTION(BlueprintCallable, Category = "LB|Component")
	virtual ULB_QuickSlotComponent* Get_QuickSlotComponent() const;

	UPROPERTY(VisibleAnywhere, Category = "LB|Component")
	TObjectPtr<ULB_QuickSlotComponent> QuickSlotComponent;
	
	UFUNCTION(BlueprintCallable, Category = "LB|Component")
	ULB_SkillComponent* Get_SkillComponent() const { return SkillComponent; }

	UPROPERTY(VisibleAnywhere, Category = "LB|Component")
	TObjectPtr<ULB_SkillComponent> SkillComponent;

	// 쓰러졌을 때 부활 게이지 (연타)
	UFUNCTION(BlueprintCallable, Category = "LB|Component")
	ULB_ReviveComponent* Get_ReviveComponent() const { return ReviveComponent; }

	UPROPERTY(VisibleAnywhere, Category = "LB|Component")
	TObjectPtr<ULB_ReviveComponent> ReviveComponent;
#pragma  endregion 
	
#pragma region GAS
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	ULB_AttributeSet* GetAttributeSet() const { return AttributeSet; }

	// 서버 전용, 1회만 실행 (GasComponent가 호출)
	void InitializePlayerDA();

	// 시작값(또는 세이브 값) 적용이 끝났는지. 끝나기 전에는 저장할 진행값이 없다
	bool IsStartupApplied() const { return bStartupApplied; }

	// 세이브의 진행값으로 시작했는지. true면 시작 아이템과 기본 무기를 다시 주지 않는다
	bool IsProgressRestored() const { return bProgressRestored; }

	void GrantDefaultGA(const ULB_PlayerDataAsset* Data);
	void ApplyDefaultAttributes(const ULB_PlayerDataAsset* Data);

	// [변경] Replicated 제거 (등록 안 된 복제 프로퍼티였음)
	// 세이브에서 고른 캐릭터가 없을 때 쓰는 기본값 (게임 맵을 에디터에서 바로 켰을 때, 참가자)
	UPROPERTY(EditDefaultsOnly, Category = "LB|GAS")
	TSoftObjectPtr<ULB_PlayerDataAsset> CharacterData;

	// 유형 태그 → ClassInfo → PlayerDataAsset (DA_ClassRegistry, 캐릭터 생성 화면과 같은 에셋)
	UPROPERTY(EditDefaultsOnly, Category = "LB|GAS")
	TObjectPtr<ULB_DA_ClassRegistry> ClassRegistry;

	// 상태 태그 → 해당 태그를 부여하는 Infinite GE
	UPROPERTY(EditDefaultsOnly, Category = "LB|GAS")
	TMap<FGameplayTag, TSubclassOf<UGameplayEffect>> StateTagToGE;

	UPROPERTY(VisibleAnywhere, Category = "LB|GAS")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY()
	TObjectPtr<ULB_AttributeSet> AttributeSet;

#pragma endregion  

#pragma region Level
	int32 GetCharacterLevel() const;

	// 서버 전용. 경험치를 더하고, 필요량을 넘으면 레벨업까지 처리한다 (한 번에 여러 레벨도 가능)
	UFUNCTION(BlueprintCallable, Category = "LB|Level")
	void AddExp(float Amount);

	// true면 레벨업할 때 체력과 스태미나를 가득 채운다
	UPROPERTY(EditDefaultsOnly, Category = "LB|Level")
	bool bRefillOnLevelUp = true;
#pragma endregion

#pragma region Appearance
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// 클라이언트에서 자기 PlayerState가 처음 준비됐을 때 엔진이 호출. 여기서 내 세이브의 외형을 서버로 보낸다
	virtual void ClientInitialize(AController* C) override;

	const FLB_AppearanceData& GetAppearance() const { return Appearance; }

	// 외형 변경 요청. 서버면 바로 적용, 클라이언트면 서버로 보낸다
	UFUNCTION(BlueprintCallable, Category = "LB|Appearance")
	void RequestSetAppearance(const FLB_AppearanceData& NewAppearance);
#pragma endregion

private:
	UFUNCTION(Server, Reliable)
	void ServerSetAppearance(const FLB_AppearanceData& NewAppearance);

	UFUNCTION()
	void OnRep_Appearance();

	// 지금 조종 중인 Pawn의 AppearanceComponent에 적용 (Pawn이 아직 없으면 Pawn 쪽에서 가져간다)
	void PushAppearanceToPawn() const;

	UPROPERTY(ReplicatedUsing = OnRep_Appearance)
	FLB_AppearanceData Appearance;

	UFUNCTION()
	void HandleInventoryUpdated();

	UFUNCTION()
	void HandleQuickSlotUpdated(ELB_QuickSlotType SlotType, int32 SlotIndex, FName NewItemCode); 
	
	FActiveGameplayEffectHandle CurrentStateGEHandle;

	// [변경] 리스폰 때 어빌리티/GE가 중복 적용되지 않게 하는 가드
	bool bStartupApplied = false;

	bool bProgressRestored = false;

	// InitializePlayerDA에서 고른 직업 DA. 레벨업할 때 LevelStatTable을 다시 읽는 데 쓴다
	UPROPERTY()
	TObjectPtr<const ULB_PlayerDataAsset> CurrentPlayerData;

	// 현재 Level의 DT 행으로 필요 경험치와 스탯(Base 값)을 맞춘다. 새 캐릭터, 세이브 로드, 레벨업이 모두 이 함수를 쓴다.
	// 더하지 않고 덮어쓰므로 여러 번 불러도 값이 쌓이지 않고, 장비 GE로 더해진 값은 그대로 남는다
	void ApplyLevelStats(bool bRefill);

	// 이 PlayerState가 세이브의 현재 캐릭터를 쓸 수 있는지 (서버에서 로컬로 조종하는 플레이어 = 호스트/싱글)
	bool CanUseLocalSave() const;

	// 세이브의 현재 캐릭터 유형으로 DA를 고르고, 없으면 CharacterData
	const ULB_PlayerDataAsset* ResolvePlayerData() const;

	// 세이브의 외형, 레벨, 이름을 PlayerState / AttributeSet에 넣는다
	void ApplySavedCharacterInfo();

	// 세이브의 경험치·골드·인벤토리·장비·스킬·퀵슬롯을 되돌린다. 저장된 진행값이 없으면 false
	bool RestoreSavedProgress();
};
