// LB_SaveSubsystem.cpp
#include "Subsystem/LB_SaveSubsystem.h"

#include "Utility/Save/LB_CharacterSaveGame.h"
#include "Utility/Save/LB_SaveIndexGame.h"
#include "Component/LB_InventoryComponent.h"
#include "Component/LB_QuickSlotComponent.h"
#include "Component/LB_SkillComponent.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "GAS/Attribute/LB_AttributeSet.h"
#include "Kismet/GameplayStatics.h"
#include "PlayerState/LB_PlayerState.h"
#include "Utility/LB_NativeGameplayTag.h"

DEFINE_LOG_CATEGORY_STATIC(LogLBSave, Log, All);

namespace
{
	const TCHAR* IndexSlotName = TEXT("LB_Index");
	const TCHAR* CharacterSlotPrefix = TEXT("LB_Char_");
	constexpr int32 UserIndex = 0;
}

ULB_SaveSubsystem* ULB_SaveSubsystem::Get(const UObject* WorldContextObject)
{
	const UGameInstance* GI = UGameplayStatics::GetGameInstance(WorldContextObject);
	if (!GI)
		return nullptr;

	return GI->GetSubsystem<ULB_SaveSubsystem>();
}

void ULB_SaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	LoadIndex();
}

// ---- 슬롯 목록 ----

TArray<FLB_CharacterSummary> ULB_SaveSubsystem::GetSlotSummaries() const
{
	if (!Index)
	{
		TArray<FLB_CharacterSummary> Empty;
		Empty.SetNum(MaxSlots);
		return Empty;
	}

	return Index->Slots;
}

bool ULB_SaveSubsystem::HasAnyCharacter() const
{
	if (!Index)
		return false;

	for (const FLB_CharacterSummary& Summary : Index->Slots)
	{
		if (Summary.bUsed)
			return true;
	}

	return false;
}

int32 ULB_SaveSubsystem::FindEmptySlot() const
{
	if (!Index)
		return INDEX_NONE;

	for (int32 i = 0; i < Index->Slots.Num(); ++i)
	{
		if (!Index->Slots[i].bUsed)
			return i;
	}

	return INDEX_NONE;
}

// ---- 이름 ----

bool ULB_SaveSubsystem::ValidateNameFormat(const FString& InName, FText& OutError)
{
	const FString Name = InName.TrimStartAndEnd();

	if (Name.IsEmpty())
	{
		OutError = FText::FromString(TEXT("이름을 입력해 주세요."));
		return false;
	}

	if (Name.Len() < MinNameLength || Name.Len() > MaxNameLength)
	{
		OutError = FText::FromString(FString::Printf(TEXT("이름은 %d~%d자로 입력해 주세요."), MinNameLength, MaxNameLength));
		return false;
	}

	for (const TCHAR Ch : Name)
	{
		if (!IsAllowedNameChar(Ch))
		{
			OutError = FText::FromString(TEXT("한글, 영문, 숫자만 쓸 수 있어요."));
			return false;
		}
	}

	OutError = FText::GetEmpty();
	return true;
}

bool ULB_SaveSubsystem::IsNameTaken(const FString& InName) const
{
	// TODO(서버): 서버 저장으로 바꾸면 여기서 서버에 묻는다
	if (!Index)
		return false;

	const FString Key = NormalizeName(InName);
	if (Key.IsEmpty())
		return false;

	for (const FLB_CharacterSummary& Summary : Index->Slots)
	{
		if (!Summary.bUsed)
			continue;

		if (NormalizeName(Summary.CharacterName) == Key)
			return true;
	}

	return false;
}

// ---- 생성 / 삭제 ----

ELB_CreateCharacterResult ULB_SaveSubsystem::CreateCharacter(const FString& InName, FGameplayTag ClassTag, const FLB_AppearanceData& Appearance, int32& OutSlotIndex)
{
	OutSlotIndex = INDEX_NONE;

	FText Error;
	if (!ValidateNameFormat(InName, Error))
		return ELB_CreateCharacterResult::InvalidName;

	if (!ClassTag.IsValid() || !ClassTag.MatchesTag(TAG_Class) || ClassTag.MatchesTagExact(TAG_Class))
		return ELB_CreateCharacterResult::InvalidClass;

	// 생성 직전에 한 번 더 확인 (서버 기준이 되면 그 사이에 이름이 선점될 수 있음)
	if (IsNameTaken(InName))
		return ELB_CreateCharacterResult::NameTaken;

	const int32 SlotIndex = FindEmptySlot();
	if (SlotIndex == INDEX_NONE)
		return ELB_CreateCharacterResult::NoEmptySlot;

	const FDateTime Now = FDateTime::UtcNow();

	FLB_CharacterSaveData Data;
	Data.CharacterName = InName.TrimStartAndEnd();
	Data.ClassTag = ClassTag;
	Data.Appearance = Appearance;
	Data.Level = 1;
	Data.CreatedAt = Now;
	Data.LastPlayed = Now;

	if (!WriteSlot(SlotIndex, Data))
		return ELB_CreateCharacterResult::SaveFailed;

	Index->Slots[SlotIndex] = MakeSummary(Data);
	if (!SaveIndex())
	{
		// 목록 저장에 실패하면 슬롯 파일도 되돌려서 반쪽짜리 캐릭터를 남기지 않는다
		UGameplayStatics::DeleteGameInSlot(GetSlotName(SlotIndex), UserIndex);
		Index->Slots[SlotIndex] = FLB_CharacterSummary();
		return ELB_CreateCharacterResult::SaveFailed;
	}

	CurrentCharacter = Data;
	CurrentSlotIndex = SlotIndex;
	OutSlotIndex = SlotIndex;

	UE_LOG(LogLBSave, Log, TEXT("캐릭터 생성: 슬롯 %d, %s (%s)"), SlotIndex, *Data.CharacterName, *ClassTag.ToString());
	return ELB_CreateCharacterResult::Success;
}

bool ULB_SaveSubsystem::DeleteCharacter(int32 SlotIndex)
{
	if (!Index || !IsValidSlotIndex(SlotIndex))
		return false;

	if (!Index->Slots[SlotIndex].bUsed)
		return false;

	const FString DeletedName = Index->Slots[SlotIndex].CharacterName;

	const FString SlotName = GetSlotName(SlotIndex);
	if (UGameplayStatics::DoesSaveGameExist(SlotName, UserIndex))
		UGameplayStatics::DeleteGameInSlot(SlotName, UserIndex);

	// 목록에서 빠지면 그 이름은 바로 다시 쓸 수 있다
	Index->Slots[SlotIndex] = FLB_CharacterSummary();
	SaveIndex();

	if (CurrentSlotIndex == SlotIndex)
	{
		CurrentSlotIndex = INDEX_NONE;
		CurrentCharacter = FLB_CharacterSaveData();
	}

	UE_LOG(LogLBSave, Log, TEXT("캐릭터 삭제: 슬롯 %d, %s"), SlotIndex, *DeletedName);
	return true;
}

// ---- 현재 캐릭터 ----

bool ULB_SaveSubsystem::SelectCharacter(int32 SlotIndex)
{
	if (!Index || !IsValidSlotIndex(SlotIndex))
		return false;

	if (!Index->Slots[SlotIndex].bUsed)
		return false;

	const ULB_CharacterSaveGame* SaveGame = LoadSlot(SlotIndex);
	if (!SaveGame)
		return false;

	CurrentCharacter = SaveGame->Data;
	CurrentSlotIndex = SlotIndex;
	return true;
}

bool ULB_SaveSubsystem::SaveCurrentCharacter()
{
	return SaveCurrentCharacterToSlot(CurrentSlotIndex);
}

bool ULB_SaveSubsystem::SaveCurrentCharacterToSlot(int32 SlotIndex)
{
	if (!Index || !HasCurrentCharacter() || !IsValidSlotIndex(SlotIndex))
		return false;

	FLB_CharacterSaveData Data = CurrentCharacter;
	CollectProgress(Data);
	Data.LastPlayed = FDateTime::UtcNow();

	if (!WriteSlot(SlotIndex, Data))
		return false;

	Index->Slots[SlotIndex] = MakeSummary(Data);
	if (!SaveIndex())
		return false;

	CurrentCharacter = Data;
	CurrentSlotIndex = SlotIndex;

	UE_LOG(LogLBSave, Log, TEXT("캐릭터 저장: 슬롯 %d, %s"), SlotIndex, *Data.CharacterName);
	return true;
}

// ---- 내부 ----

void ULB_SaveSubsystem::CollectProgress(FLB_CharacterSaveData& Data) const
{
	// 메뉴 맵처럼 ALB_PlayerState가 없으면 기존 값 유지
	const APlayerController* PC = GetGameInstance()->GetFirstLocalPlayerController();
	const ALB_PlayerState* PS = PC ? PC->GetPlayerState<ALB_PlayerState>() : nullptr;
	const ULB_AttributeSet* Attributes = PS ? PS->GetAttributeSet() : nullptr;
	if (!Attributes)
		return;

	// 초기화 전에 모으면 빈 인벤토리로 덮어쓰게 된다.
	// TODO(멀티): 참가자는 자기 세이브가 아니라 기본값으로 플레이하므로, 세이브를 서버로 보내는 기능이 생기기 전까지 모으지 않는다.
	if (!PS->HasAuthority() || !PS->IsStartupApplied())
		return;

	// 장비·버프로 더해진 값이 저장되지 않게 Base 값을 쓴다
	Data.Level = FMath::Max(1, FMath::RoundToInt32(Attributes->Level.GetBaseValue()));

	FLB_CharacterProgress& Progress = Data.Progress;
	Progress.Exp = Attributes->Exp.GetBaseValue();
	Progress.MaxExp = Attributes->MaxExp.GetBaseValue();
	Progress.Gold = Attributes->Gold.GetBaseValue();

	if (const ULB_InventoryComponent* Inventory = PS->Get_InventoryComponent())
		Inventory->ExportSaveData(Progress.Inventory);

	if (const ULB_SkillComponent* Skills = PS->Get_SkillComponent())
	{
		Progress.Skills = Skills->GetLearnedSkills();
		Progress.SkillPoints = Skills->GetSkillPoints();
	}

	if (const ULB_QuickSlotComponent* QuickSlots = PS->Get_QuickSlotComponent())
		QuickSlots->ExportSaveData(Progress.QuickSkills, Progress.QuickItems);

	Progress.bSaved = true;
}

FString ULB_SaveSubsystem::GetSlotName(int32 SlotIndex)
{
	return FString::Printf(TEXT("%s%d"), CharacterSlotPrefix, SlotIndex);
}

FString ULB_SaveSubsystem::NormalizeName(const FString& InName)
{
	// 한글은 대소문자가 없고, 영문만 소문자로 맞춘다
	return InName.TrimStartAndEnd().ToLower();
}

bool ULB_SaveSubsystem::IsAllowedNameChar(TCHAR Ch)
{
	if (Ch >= TEXT('0') && Ch <= TEXT('9'))
		return true;

	if (Ch >= TEXT('A') && Ch <= TEXT('Z'))
		return true;

	if (Ch >= TEXT('a') && Ch <= TEXT('z'))
		return true;

	// 한글 완성형 (가~힣). 조합 중인 자모(ㄱ, ㅏ 등)는 막는다
	return Ch >= 0xAC00 && Ch <= 0xD7A3;
}

bool ULB_SaveSubsystem::IsValidSlotIndex(int32 SlotIndex)
{
	return SlotIndex >= 0 && SlotIndex < MaxSlots;
}

void ULB_SaveSubsystem::LoadIndex()
{
	Index = nullptr;

	if (UGameplayStatics::DoesSaveGameExist(IndexSlotName, UserIndex))
		Index = Cast<ULB_SaveIndexGame>(UGameplayStatics::LoadGameFromSlot(IndexSlotName, UserIndex));

	if (!Index)
	{
		RebuildIndexFromSlots();
		return;
	}

	Index->Slots.SetNum(MaxSlots);

	// 목록과 실제 슬롯 파일이 어긋났으면 바로잡는다 (파일을 직접 지운 경우 등)
	bool bChanged = false;
	for (int32 i = 0; i < MaxSlots; ++i)
	{
		const bool bFileExists = UGameplayStatics::DoesSaveGameExist(GetSlotName(i), UserIndex);
		if (Index->Slots[i].bUsed == bFileExists)
			continue;

		if (bFileExists)
		{
			if (const ULB_CharacterSaveGame* SaveGame = LoadSlot(i))
				Index->Slots[i] = MakeSummary(SaveGame->Data);
		}
		else
		{
			Index->Slots[i] = FLB_CharacterSummary();
		}

		bChanged = true;
	}

	if (bChanged)
		SaveIndex();
}

bool ULB_SaveSubsystem::SaveIndex()
{
	if (!Index)
		return false;

	Index->SaveVersion = CurrentSaveVersion;

	const bool bSaved = UGameplayStatics::SaveGameToSlot(Index, IndexSlotName, UserIndex);
	if (!bSaved)
		UE_LOG(LogLBSave, Error, TEXT("목록 세이브 저장 실패"));

	return bSaved;
}

void ULB_SaveSubsystem::RebuildIndexFromSlots()
{
	Index = Cast<ULB_SaveIndexGame>(UGameplayStatics::CreateSaveGameObject(ULB_SaveIndexGame::StaticClass()));
	if (!Index)
		return;

	Index->Slots.SetNum(MaxSlots);

	bool bFoundAny = false;
	for (int32 i = 0; i < MaxSlots; ++i)
	{
		if (const ULB_CharacterSaveGame* SaveGame = LoadSlot(i))
		{
			Index->Slots[i] = MakeSummary(SaveGame->Data);
			bFoundAny = true;
		}
	}

	// 처음 실행이면 빈 목록을 만들어 두기만 한다
	if (bFoundAny)
		SaveIndex();
}

ULB_CharacterSaveGame* ULB_SaveSubsystem::LoadSlot(int32 SlotIndex) const
{
	const FString SlotName = GetSlotName(SlotIndex);
	if (!UGameplayStatics::DoesSaveGameExist(SlotName, UserIndex))
		return nullptr;

	ULB_CharacterSaveGame* SaveGame = Cast<ULB_CharacterSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, UserIndex));
	if (!SaveGame)
	{
		UE_LOG(LogLBSave, Warning, TEXT("슬롯 %d 읽기 실패"), SlotIndex);
		return nullptr;
	}

	if (!MigrateSlot(*SaveGame))
	{
		UE_LOG(LogLBSave, Warning, TEXT("슬롯 %d: 지금 게임보다 새 버전(%d)이라 읽지 않음"), SlotIndex, SaveGame->SaveVersion);
		return nullptr;
	}

	if (!SaveGame->Data.IsValid())
		return nullptr;

	return SaveGame;
}

bool ULB_SaveSubsystem::WriteSlot(int32 SlotIndex, const FLB_CharacterSaveData& Data)
{
	ULB_CharacterSaveGame* SaveGame = Cast<ULB_CharacterSaveGame>(UGameplayStatics::CreateSaveGameObject(ULB_CharacterSaveGame::StaticClass()));
	if (!SaveGame)
		return false;

	SaveGame->SaveVersion = CurrentSaveVersion;
	SaveGame->Data = Data;

	// TODO(저장 확장): 자동 저장이 잦아지면 AsyncSaveGameToSlot으로 바꾼다
	const bool bSaved = UGameplayStatics::SaveGameToSlot(SaveGame, GetSlotName(SlotIndex), UserIndex);
	if (!bSaved)
		UE_LOG(LogLBSave, Error, TEXT("슬롯 %d 저장 실패"), SlotIndex);

	return bSaved;
}

bool ULB_SaveSubsystem::MigrateSlot(ULB_CharacterSaveGame& SaveGame)
{
	if (SaveGame.SaveVersion > CurrentSaveVersion)
		return false;

	// 버전별로 한 단계씩 올린다.
	// 1 → 2: Progress 추가. 옛 파일은 Progress.bSaved가 false라 PlayerState가 시작 아이템을 준다 (따로 바꿀 값 없음)
	// 예) if (SaveGame.SaveVersion < 3) { 새 값 채우기; SaveGame.SaveVersion = 3; }

	SaveGame.SaveVersion = CurrentSaveVersion;
	return true;
}

FLB_CharacterSummary ULB_SaveSubsystem::MakeSummary(const FLB_CharacterSaveData& Data)
{
	FLB_CharacterSummary Summary;
	Summary.bUsed = true;
	Summary.CharacterName = Data.CharacterName;
	Summary.ClassTag = Data.ClassTag;
	Summary.Level = Data.Level;
	Summary.LastPlayed = Data.LastPlayed;
	return Summary;
}
