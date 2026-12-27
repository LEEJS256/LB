// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Utility/Save/LB_SaveTypes.h"
#include "LB_SaveSubsystem.generated.h"

class ULB_SaveIndexGame;
class ULB_CharacterSaveGame;

/**
 * 세이브 창구. UI·PlayerState는 세이브 파일을 직접 만지지 않고 여기만 거친다.
 * - 파일: 목록 세이브 LB_Index 1개 + 캐릭터 슬롯 LB_Char_0 ~ LB_Char_3
 * - 이름 중복 확인은 지금은 내 세이브 기준(IsNameTaken). 서버 저장으로 바꿀 때 이 클래스 안만 바꾼다.
 * - 삭제한 캐릭터의 이름은 목록에서 빠지므로 바로 다시 쓸 수 있다.
 * - 멀티: 각자 자기 PC에 자기 캐릭터를 저장한다. 참가자의 진행값은 아직 서버로 전달하지 않으므로 갱신하지 않는다.
 */
UCLASS()
class LB_API ULB_SaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxSlots = 4;
	static constexpr int32 CurrentSaveVersion = 2;
	static constexpr int32 MinNameLength = 2;
	static constexpr int32 MaxNameLength = 12;

	static ULB_SaveSubsystem* Get(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// ---- 슬롯 목록 ----

	/** 항상 MaxSlots 개. 빈 슬롯은 bUsed == false */
	UFUNCTION(BlueprintPure, Category = "LB|Save")
	TArray<FLB_CharacterSummary> GetSlotSummaries() const;

	UFUNCTION(BlueprintPure, Category = "LB|Save")
	bool HasAnyCharacter() const;

	/** 빈 슬롯 번호. 없으면 INDEX_NONE */
	UFUNCTION(BlueprintPure, Category = "LB|Save")
	int32 FindEmptySlot() const;

	// ---- 이름 ----

	/** 형식 규칙: 앞뒤 공백 제거 후 2~12자, 한글(완성형)/영문/숫자 */
	UFUNCTION(BlueprintPure, Category = "LB|Save")
	static bool ValidateNameFormat(const FString& InName, FText& OutError);

	/** 내 세이브에 같은 이름이 있는지 (공백 제거, 영문 대소문자 무시) */
	UFUNCTION(BlueprintPure, Category = "LB|Save")
	bool IsNameTaken(const FString& InName) const;

	// ---- 생성 / 삭제 ----

	/** 빈 슬롯에 새 캐릭터를 만들고 바로 현재 캐릭터로 고른다 */
	UFUNCTION(BlueprintCallable, Category = "LB|Save")
	ELB_CreateCharacterResult CreateCharacter(const FString& InName, FGameplayTag ClassTag, const FLB_AppearanceData& Appearance, int32& OutSlotIndex);

	/** 슬롯 파일과 목록 요약을 같이 지운다 */
	UFUNCTION(BlueprintCallable, Category = "LB|Save")
	bool DeleteCharacter(int32 SlotIndex);

	// ---- 현재 캐릭터 (맵 이동 후에도 GameInstance에 남음) ----

	/** 슬롯을 읽어서 현재 캐릭터로 고른다 (이어하기) */
	UFUNCTION(BlueprintCallable, Category = "LB|Save")
	bool SelectCharacter(int32 SlotIndex);

	UFUNCTION(BlueprintPure, Category = "LB|Save")
	bool HasCurrentCharacter() const { return CurrentSlotIndex != INDEX_NONE; }

	UFUNCTION(BlueprintPure, Category = "LB|Save")
	int32 GetCurrentSlotIndex() const { return CurrentSlotIndex; }

	UFUNCTION(BlueprintPure, Category = "LB|Save")
	FLB_CharacterSaveData GetCurrentCharacter() const { return CurrentCharacter; }

	/** 현재 캐릭터를 슬롯과 목록에 저장 (자동 저장 시점에서 호출) */
	UFUNCTION(BlueprintCallable, Category = "LB|Save")
	bool SaveCurrentCharacter();

	/**
	 * 현재 캐릭터를 고른 슬롯에 저장하고, 그 슬롯을 현재 슬롯으로 삼는다 (게임 메뉴의 세이브).
	 * 원래 슬롯은 마지막 저장 상태로 남는다. 다른 캐릭터가 있던 슬롯이면 덮어써서 사라진다 (확인은 UI에서).
	 */
	UFUNCTION(BlueprintCallable, Category = "LB|Save")
	bool SaveCurrentCharacterToSlot(int32 SlotIndex);

private:
	static FString GetSlotName(int32 SlotIndex);
	static FString NormalizeName(const FString& InName);
	static bool IsAllowedNameChar(TCHAR Ch);
	static bool IsValidSlotIndex(int32 SlotIndex);

	/** 목록을 읽는다. 없거나 깨졌으면 슬롯 파일로 다시 만든다 */
	void LoadIndex();
	bool SaveIndex();
	void RebuildIndexFromSlots();

	/** 슬롯 파일을 읽어 버전을 맞춘다. 실패하면 nullptr */
	ULB_CharacterSaveGame* LoadSlot(int32 SlotIndex) const;
	bool WriteSlot(int32 SlotIndex, const FLB_CharacterSaveData& Data);

	/** 내 PlayerState의 현재 진행값을 Data에 모은다. 모을 수 없는 상황이면 기존 값을 그대로 둔다 */
	void CollectProgress(FLB_CharacterSaveData& Data) const;

	/** 옛 버전 데이터를 현재 버전으로 올린다. 지금 버전보다 높으면 false */
	static bool MigrateSlot(ULB_CharacterSaveGame& SaveGame);

	static FLB_CharacterSummary MakeSummary(const FLB_CharacterSaveData& Data);

	UPROPERTY()
	TObjectPtr<ULB_SaveIndexGame> Index;

	UPROPERTY()
	FLB_CharacterSaveData CurrentCharacter;

	int32 CurrentSlotIndex = INDEX_NONE;
};
