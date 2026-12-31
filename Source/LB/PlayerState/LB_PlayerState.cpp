// LB_PlayerState.cpp
#include "LB_PlayerState.h"
#include "AbilitySystemComponent.h"
#include "Component/LB_AppearanceComponent.h"
#include "Component/LB_InventoryComponent.h"
#include "Component/LB_QuickSlotComponent.h"
#include "Component/LB_SkillComponent.h"
#include "Component/LB_ReviveComponent.h"
#include "Data/LB_DA_ClassInfo.h"
#include "Data/LB_DT_LevelExp.h"
#include "Data/LB_DT_LevelStat.h"
#include "Data/LB_PlayerDataAsset.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "Subsystem/LB_GISubsystem_Data.h"
#include "Subsystem/LB_SaveSubsystem.h"
#include "GAS/Attribute/LB_AttributeSet.h"
#include "Utility/LB_NativeGameplayTag.h"

ALB_PlayerState::ALB_PlayerState()
{
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("ASC"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	InventoryComponent = CreateDefaultSubobject<ULB_InventoryComponent>(TEXT("InventoryComponent"));
	InventoryComponent->SetIsReplicated(true);

	QuickSlotComponent = CreateDefaultSubobject<ULB_QuickSlotComponent>(TEXT("QuickSlotComponent"));
	QuickSlotComponent->SetIsReplicated(true);

	SkillComponent = CreateDefaultSubobject<ULB_SkillComponent>(TEXT("SkillComponent"));
	SkillComponent->SetIsReplicated(true);

	ReviveComponent = CreateDefaultSubobject<ULB_ReviveComponent>(TEXT("ReviveComponent"));
	ReviveComponent->SetIsReplicated(true);

	// 같은 액터의 서브오브젝트라 ASC에 자동 등록됨
	AttributeSet = CreateDefaultSubobject<ULB_AttributeSet>(TEXT("AttributeSet"));

	// s나중에 조정해야함
	SetNetUpdateFrequency(100.f);
}

void ALB_PlayerState::GrantDefaultItems(const ULB_PlayerDataAsset* Data)
{
	if (!HasAuthority() || !Data || !InventoryComponent)
		return;

	for (const FLB_StartupItem& Item : Data->StartupItems)
	{
		if (Item.ItemCode.IsNone())
			continue;

		const int32 Remain = InventoryComponent->AddItem(Item.ItemCode, Item.Count);
		if (Remain > 0)
		{
			// 코드 오타(DT에 없는 RowName)거나 칸 부족
			UE_LOG(LogTemp, Warning, TEXT("[PS] 시작 아이템 %s: %d개 못 넣음"),
				*Item.ItemCode.ToString(), Remain);
		}
	}
}

ULB_InventoryComponent* ALB_PlayerState::Get_InventoryComponent() const
{
	return InventoryComponent;
}

ULB_QuickSlotComponent* ALB_PlayerState::Get_QuickSlotComponent() const
{
	return QuickSlotComponent;
}

void ALB_PlayerState::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (InventoryComponent)
	{
		InventoryComponent->OnInventoryUpdated.AddUniqueDynamic(this, &ALB_PlayerState::HandleInventoryUpdated);
	}

	if (QuickSlotComponent)
	{
		QuickSlotComponent->OnQuickSlotUpdated.AddUniqueDynamic(this, &ALB_PlayerState::HandleQuickSlotUpdated);
	}

}

UAbilitySystemComponent* ALB_PlayerState::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ALB_PlayerState::InitializePlayerDA()
{
	if (!HasAuthority() || bStartupApplied || !AbilitySystemComponent)
		return;

	const ULB_PlayerDataAsset* PlayerDA = ResolvePlayerData();
	if (!PlayerDA)
		return;

	bStartupApplied = true;
	CurrentPlayerData = PlayerDA;

	GrantDefaultGA(PlayerDA);
	ApplyDefaultAttributes(PlayerDA);

	if (SkillComponent)
	{
		SkillComponent->InitAvailableSkills(PlayerDA->AvailableSkills);
	}

	// 저장된 진행값이 있으면 그걸로 시작하고, 없을 때(새 캐릭터, 옛 세이브)만 시작 아이템을 준다
	bProgressRestored = RestoreSavedProgress();
	if (!bProgressRestored)
		GrantDefaultItems(PlayerDA);

	// DA의 기본 이름(Player_Name) 위에 세이브 캐릭터 이름을 덮는다
	ApplySavedCharacterInfo();

	// 레벨과 장비가 다 정해진 뒤에 그 레벨의 스탯을 넣는다. 세이브에는 체력이 없으므로 가득 찬 상태로 시작
	ApplyLevelStats(true);
}

int32 ALB_PlayerState::GetCharacterLevel() const
{
	return AttributeSet ? FMath::Max(1, FMath::RoundToInt32(AttributeSet->Level.GetBaseValue())) : 1;
}

void ALB_PlayerState::ApplyLevelStats(bool bRefill)
{
	if (!HasAuthority() || !AttributeSet || !AbilitySystemComponent)
		return;

	const int32 Level = GetCharacterLevel();

	// 필요 경험치는 세이브 값보다 DT가 우선. 나중에 표를 고쳐도 옛 세이브에 바로 반영된다
	const ULB_GISubsystem_Data* DataSubsystem = ULB_GISubsystem_Data::Get_Subsystem_Data(this);
	if (const FLB_DT_LevelExp* ExpRow = DataSubsystem ? DataSubsystem->FindLevelExpRow(Level) : nullptr)
		AttributeSet->SetMaxExp(ExpRow->ExpToNext);

	const UDataTable* StatTable = CurrentPlayerData ? CurrentPlayerData->LevelStatTable.Get() : nullptr;
	const FLB_DT_LevelStat* StatRow = StatTable
		? StatTable->FindRow<FLB_DT_LevelStat>(FName(*FString::FromInt(Level)), TEXT("ApplyLevelStats"), false)
		: nullptr;

	if (StatRow)
	{
		AttributeSet->SetMaxHealth(StatRow->MaxHealth);
		AttributeSet->SetMaxStamina(StatRow->MaxStamina);
		AttributeSet->SetAttack(StatRow->Attack);
		AttributeSet->SetArmor(StatRow->Armor);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[PS] %s: 레벨 %d 스탯 행이 없어 기존 스탯 유지 (DA의 LevelStatTable 확인)"),
			*GetNameSafe(CurrentPlayerData), Level);
	}

	// 테이블이 없으면 DA의 시작 체력을 그대로 둔다. 쓰러진 상태에서는 체력을 채우지 않는다 (부활 GA가 담당)
	if (!StatRow || !bRefill || AbilitySystemComponent->HasMatchingGameplayTag(TAG_State_Death))
		return;

	AttributeSet->SetHealth(AttributeSet->GetMaxHealth());
	AttributeSet->SetStamina(AttributeSet->GetMaxStamina());
}

void ALB_PlayerState::AddExp(float Amount)
{
	if (!HasAuthority() || !bStartupApplied || !AttributeSet || Amount <= 0.f)
		return;

	const int32 OldLevel = GetCharacterLevel();
	const ULB_GISubsystem_Data* DataSubsystem = ULB_GISubsystem_Data::Get_Subsystem_Data(this);
	const FLB_DT_LevelExp* Row = DataSubsystem ? DataSubsystem->FindLevelExpRow(OldLevel) : nullptr;
	if (!Row)
	{
		UE_LOG(LogTemp, Warning, TEXT("[PS] DT_LevelExp에 레벨 %d 행이 없어 경험치를 주지 못함"), OldLevel);
		return;
	}

	int32 NewLevel = OldLevel;
	int32 GainedSkillPoints = 0;
	float NewExp = AttributeSet->Exp.GetBaseValue() + Amount;

	while (Row->ExpToNext > 0.f && NewExp >= Row->ExpToNext)
	{
		const FLB_DT_LevelExp* NextRow = DataSubsystem->FindLevelExpRow(NewLevel + 1);
		if (!NextRow)
			break;	// 최대 레벨

		NewExp -= Row->ExpToNext;
		GainedSkillPoints += NextRow->SkillPoints;
		++NewLevel;
		Row = NextRow;
	}

	if (NewLevel > OldLevel)
	{
		AttributeSet->SetLevel(NewLevel);
		ApplyLevelStats(bRefillOnLevelUp);

		if (SkillComponent)
			SkillComponent->AddSkillPoints(GainedSkillPoints);
	}

	// 최대 레벨에서는 바가 가득 찬 상태로 멈춘다
	AttributeSet->SetExp(FMath::Min(NewExp, Row->ExpToNext));
}

bool ALB_PlayerState::CanUseLocalSave() const
{
	// 세이브는 각자 PC의 GameInstance에 있다.
	// 서버에서 읽을 수 있는 건 서버 PC 주인(호스트) 것뿐이라, 참가자는 다음 단계(RPC로 전달)까지 기본값을 쓴다.
	if (!HasAuthority())
		return false;

	const APlayerController* PC = GetPlayerController();
	return PC && PC->IsLocalController();
}

const ULB_PlayerDataAsset* ALB_PlayerState::ResolvePlayerData() const
{
	if (CanUseLocalSave() && ClassRegistry)
	{
		const ULB_SaveSubsystem* Save = ULB_SaveSubsystem::Get(this);
		if (Save && Save->HasCurrentCharacter())
		{
			const FGameplayTag ClassTag = Save->GetCurrentCharacter().ClassTag;
			const ULB_DA_ClassInfo* ClassInfo = ClassRegistry->FindClassOrDefault(ClassTag);

			if (const ULB_PlayerDataAsset* ClassDA = ClassInfo ? ClassInfo->PlayerData.LoadSynchronous() : nullptr)
				return ClassDA;

			UE_LOG(LogTemp, Warning, TEXT("[PS] 유형 %s의 PlayerData가 비어 있음 - CharacterData 사용"), *ClassTag.ToString());
		}
	}

	return CharacterData.LoadSynchronous();
}

void ALB_PlayerState::ApplySavedCharacterInfo()
{
	if (!CanUseLocalSave())
		return;

	const ULB_SaveSubsystem* Save = ULB_SaveSubsystem::Get(this);
	if (!Save || !Save->HasCurrentCharacter())
		return;

	const FLB_CharacterSaveData Current = Save->GetCurrentCharacter();
	RequestSetAppearance(Current.Appearance);

	// 진행값이 없는 새 캐릭터는 1레벨로 저장되므로, DA 시작 레벨보다 높을 때만 덮는다
	if (AttributeSet && (bProgressRestored || Current.Level > AttributeSet->GetLevel()))
		AttributeSet->SetLevel(Current.Level);

	if (Current.CharacterName.IsEmpty())
		return;

	SetPlayerName(Current.CharacterName);

	if (AttributeSet)
		AttributeSet->Set_PlayerName(FName(*Current.CharacterName));
}

bool ALB_PlayerState::RestoreSavedProgress()
{
	if (!CanUseLocalSave())
		return false;

	const ULB_SaveSubsystem* Save = ULB_SaveSubsystem::Get(this);
	if (!Save || !Save->HasCurrentCharacter())
		return false;

	const FLB_CharacterProgress Progress = Save->GetCurrentCharacter().Progress;
	if (!Progress.bSaved)
		return false;

	if (AttributeSet)
	{
		if (Progress.MaxExp > 0.f)
			AttributeSet->SetMaxExp(Progress.MaxExp);

		AttributeSet->SetExp(Progress.Exp);
		AttributeSet->SetGold(Progress.Gold);
	}

	if (InventoryComponent)
		InventoryComponent->ImportSaveData(Progress.Inventory);

	// 퀵슬롯은 배운 스킬인지 확인하므로 스킬 다음에 되돌린다
	if (SkillComponent)
		SkillComponent->ImportSaveData(Progress.Skills, Progress.SkillPoints);

	if (QuickSlotComponent)
		QuickSlotComponent->ImportSaveData(Progress.QuickSkills, Progress.QuickItems);

	return true;
}

void ALB_PlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ALB_PlayerState, Appearance);
}

void ALB_PlayerState::ClientInitialize(AController* C)
{
	Super::ClientInitialize(C);

	// 호스트/싱글은 ApplySavedCharacterInfo에서 처리
	if (HasAuthority())
		return;

	const ULB_SaveSubsystem* Save = ULB_SaveSubsystem::Get(this);
	if (Save && Save->HasCurrentCharacter())
		RequestSetAppearance(Save->GetCurrentCharacter().Appearance);
}

void ALB_PlayerState::RequestSetAppearance(const FLB_AppearanceData& NewAppearance)
{
	if (!HasAuthority())
	{
		ServerSetAppearance(NewAppearance);
		return;
	}

	Appearance = NewAppearance;
	PushAppearanceToPawn();
}

void ALB_PlayerState::ServerSetAppearance_Implementation(const FLB_AppearanceData& NewAppearance)
{
	// 수치 범위는 적용할 때 AppearanceComponent가 맞춘다. 여기서는 비정상적으로 큰 배열만 거른다
	constexpr int32 MaxFaceSliders = 64;
	if (NewAppearance.FaceSliders.Num() > MaxFaceSliders)
		return;

	RequestSetAppearance(NewAppearance);
}

void ALB_PlayerState::OnRep_Appearance()
{
	PushAppearanceToPawn();
}

void ALB_PlayerState::PushAppearanceToPawn() const
{
	const APawn* OwnedPawn = GetPawn();
	if (!OwnedPawn)
		return;

	if (ULB_AppearanceComponent* Comp = OwnedPawn->FindComponentByClass<ULB_AppearanceComponent>())
		Comp->ApplyAppearance(Appearance);
}

void ALB_PlayerState::GrantDefaultGA(const ULB_PlayerDataAsset* Data)
{
	if (!Data || !AbilitySystemComponent)
		return;

	// [변경] CharacterData-> 대신 인자로 받은 Data-> 사용
	int32 InputID = 0;
	for (const TSubclassOf<UGameplayAbility>& AbilityClass : Data->StartupGA)
	{
		if (AbilityClass)
		{
			AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(AbilityClass, 1, InputID, this));
			++InputID;
		}
	}

	FGameplayEffectContextHandle Ctx = AbilitySystemComponent->MakeEffectContext();
	for (const TSubclassOf<UGameplayEffect>& GEClass : Data->StartupGE)
	{
		if (GEClass)
		{
			AbilitySystemComponent->ApplyGameplayEffectToSelf(GEClass->GetDefaultObject<UGameplayEffect>(), 1.f, Ctx);
		}
	}
}

void ALB_PlayerState::ApplyDefaultAttributes(const ULB_PlayerDataAsset* Data)
{
	if (!Data || !AttributeSet)
		return;

	// [변경] Max 계열을 먼저 세팅 (Health 클램프 대비)
	AttributeSet->SetMaxExp(Data->MaxExp);
	AttributeSet->SetMaxHealth(Data->MaxHealth);
	AttributeSet->SetMaxStamina(Data->MaxStamina);

	AttributeSet->SetHealth(Data->Health);
	AttributeSet->SetStamina(Data->Stamina);

	AttributeSet->SetAttack(Data->Attack);
	AttributeSet->SetArmor(Data->Armor);
	
	AttributeSet->SetExp(Data->Exp);       
	AttributeSet->SetLevel(Data->Level);   
	AttributeSet->SetSpeed(Data->Speed);
	AttributeSet->SetDashDistance(Data->DashDistance);
	AttributeSet->SetDashDuration(Data->DashDuration);


	
	
	AttributeSet->SetSprintWeight(Data->SprintWeight);
	AttributeSet->Set_PlayerName(Data->Player_Name);
}

void ALB_PlayerState::HandleInventoryUpdated()
{
	OnInventoryUpdated.Broadcast();
}

void ALB_PlayerState::HandleQuickSlotUpdated(ELB_QuickSlotType SlotType, int32 SlotIndex, FName NewItemCode)
{
	OnQuickSlotUpdated.Broadcast(SlotType, SlotIndex, NewItemCode);
}

