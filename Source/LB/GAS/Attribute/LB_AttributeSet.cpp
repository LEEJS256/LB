// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/Attribute/LB_AttributeSet.h"
#include "Net/UnrealNetwork.h"
#include "GameplayEffectTypes.h"   // FGameplayEffectModCallbackData 포함
#include "GameplayEffectExtension.h" // 일부 확장 관련 기능
#include "Utility/LB_NativeGameplayTag.h"

ULB_AttributeSet::ULB_AttributeSet()
{
	InitHealth(180.f);
	InitMaxHealth(200.f);
	InitStamina(50.f);
	InitMaxStamina(100.f);
	InitAttack(10.f);
	InitArmor(5.f);
	InitPoise(20.f);
	InitExp(10.f);
	InitLevel(1.f);
	InitGold(100.f);
	InitSpeed(500.f);
	InitSprintWeight(1.3f);
	InitDashDistance(100.f);
	InitDashDuration(0.3f);
	InitExp(10.f);
	InitMaxExp(100.f);     
	InitLevel(1.f);
}

void ULB_AttributeSet::Set_PlayerName(FName ArgName)
{
	PlayerName = ArgName;
}

void ULB_AttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(ULB_AttributeSet, PlayerName, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ULB_AttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ULB_AttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ULB_AttributeSet, Stamina, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ULB_AttributeSet, MaxStamina, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ULB_AttributeSet, Gold, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ULB_AttributeSet, Exp, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ULB_AttributeSet, Level, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ULB_AttributeSet, Attack, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ULB_AttributeSet, Armor, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ULB_AttributeSet, Poise, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ULB_AttributeSet, Speed, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ULB_AttributeSet, SprintWeight, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ULB_AttributeSet, DashDistance, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ULB_AttributeSet, DashDuration, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ULB_AttributeSet, Exp, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ULB_AttributeSet, MaxExp, COND_None, REPNOTIFY_Always);   
	DOREPLIFETIME_CONDITION_NOTIFY(ULB_AttributeSet, Level, COND_None, REPNOTIFY_Always);
}

void ULB_AttributeSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
	Super::PreAttributeBaseChange(Attribute, NewValue);
	if (Attribute == GetHealthAttribute())
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth());
	else if (Attribute == GetStaminaAttribute())
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxStamina());
}
void ULB_AttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetHealthAttribute())
	{
		//MaxHealth 넘지않게 하기
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth());
	}

	//스태미나 
	if (Attribute == GetStaminaAttribute())
	{
		//MaxStatmina 넘지않게 하기
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxStamina());
	}
}

void ULB_AttributeSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
	if (!ASC || !ASC->IsOwnerActorAuthoritative()) return;

	if (Attribute == GetMaxHealthAttribute() && GetHealth() > NewValue)
		ASC->ApplyModToAttribute(GetHealthAttribute(), EGameplayModOp::Override, NewValue);
	else if (Attribute == GetMaxStaminaAttribute() && GetStamina() > NewValue)
		ASC->ApplyModToAttribute(GetStaminaAttribute(), EGameplayModOp::Override, NewValue);
	
}

void ULB_AttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
	{
		HandleIncomingDamage(Data);
		return;
	}

	
	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.f, GetMaxHealth()));

		if (GetHealth() <= 0.f)
		{
			UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
			if (ASC && !ASC->HasMatchingGameplayTag(TAG_State_Death))   // 중복 사망 방지
			{
				FGameplayEventData Payload;
				Payload.EventTag   = TAG_Event_Death;
				Payload.Instigator = Data.EffectSpec.GetContext().GetOriginalInstigator(); // 킬러
				Payload.Target     = ASC->GetAvatarActor();
				ASC->HandleGameplayEvent(Payload.EventTag, &Payload);
			}
		}
	}
	
}

void ULB_AttributeSet::OnRep_PlayerName(const FName& OldName)
{
	// GAMEPLAYATTRIBUTE_REPNOTIFY(ULB_AttributeSet, Name, OldName);
}


void ULB_AttributeSet::OnRep_Speed(const FGameplayAttributeData& OldSpeed)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULB_AttributeSet, Speed, OldSpeed);
}

void ULB_AttributeSet::OnRep_Health(const FGameplayAttributeData& OldHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULB_AttributeSet, Health, OldHealth);
}

void ULB_AttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULB_AttributeSet, MaxHealth, OldMaxHealth);
}

void ULB_AttributeSet::OnRep_Stamina(const FGameplayAttributeData& OldStamina)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULB_AttributeSet, Stamina, OldStamina);
}

void ULB_AttributeSet::OnRep_MaxStamina(const FGameplayAttributeData& OldMaxStamina)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULB_AttributeSet, MaxStamina, OldMaxStamina);
}

void ULB_AttributeSet::OnRep_Exp(const FGameplayAttributeData& OldExp)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULB_AttributeSet, Exp, OldExp);
}

void ULB_AttributeSet::OnRep_MaxExp(const FGameplayAttributeData& OldMaxExp)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULB_AttributeSet, MaxExp, OldMaxExp);
}

void ULB_AttributeSet::OnRep_Level(const FGameplayAttributeData& OldLevel)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULB_AttributeSet, Level, OldLevel);
}

void ULB_AttributeSet::OnRep_Gold(const FGameplayAttributeData& OldGold)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULB_AttributeSet, Gold, OldGold);
}

void ULB_AttributeSet::OnRep_Attack(const FGameplayAttributeData& OldAttack)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULB_AttributeSet, Attack, OldAttack);
}

void ULB_AttributeSet::OnRep_Armor(const FGameplayAttributeData& OldArmor)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULB_AttributeSet, Armor, OldArmor);
}

void ULB_AttributeSet::OnRep_Poise(const FGameplayAttributeData& OldPoise)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULB_AttributeSet, Poise, OldPoise);
}

void ULB_AttributeSet::OnRep_SprintWeight(const FGameplayAttributeData& OldSprintWeight)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULB_AttributeSet, SprintWeight, OldSprintWeight);
}

void ULB_AttributeSet::OnRep_DashDistance(const FGameplayAttributeData& OldDashDistance)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULB_AttributeSet, DashDistance, OldDashDistance);
}

void ULB_AttributeSet::OnRep_DashDuration(const FGameplayAttributeData& OldDashDuration)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ULB_AttributeSet, DashDuration, OldDashDuration);
}

void ULB_AttributeSet::HandleIncomingDamage(const FGameplayEffectModCallbackData& Data)
{
	const float Damage = GetIncomingDamage();
	SetIncomingDamage(0.f);
	if (Damage <= 0.f)
		return;

	UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
	if (!ASC)
		return;
	if (ASC->HasMatchingGameplayTag(TAG_State_Death) ||
		ASC->HasMatchingGameplayTag(TAG_State_Invincible))
		return;   

	const float OldHealth = GetHealth();
	SetHealth(FMath::Clamp(OldHealth - Damage, 0.f, GetMaxHealth()));
	const float NewHealth = GetHealth();

	if (NewHealth <= 0.f)
	{
		SendDeathEvent(Data);
		return;
	}

	// 서버에서 Health가 실제로 감소하고 살아남은 경우에만 원본 Context로 한 번 알림(HitReact 0 포함)
	if (NewHealth < OldHealth && ASC->IsOwnerActorAuthoritative())
	{
		OnSurvivingDamage.Broadcast(Data.EffectSpec.GetContext());
	}

	// 살아있으면 피격 이벤트 → ULB_GA_HitReact (서버에서만 실행되는 경로)
	// 세기는 피해 Spec의 SetByCaller Data.HitReact (0 없음 / 1 약 / 2 강). 값이 없는 GE는 약피격으로 처리
	const int32 HitReactValue = FMath::RoundToInt(Data.EffectSpec.GetSetByCallerMagnitude(TAG_Data_HitReact, false, 1.f));
	if (HitReactValue <= 0)
		return;

	// Event.Hit.Light / Heavy. GA는 부모 태그 Event.Hit로 트리거되고 EventTag로 세기를 구분한다
	const FGameplayTag HitEventTag = HitReactValue >= 2 ? TAG_Event_Hit_Heavy : TAG_Event_Hit_Light;

	// Instigator = 원래 시전자(플레이어면 PlayerState), OptionalObject = 실제로 때린 액터(근접은 캐릭터, 투사체는 투사체)
	// EventMagnitude = 피격 모션 랜덤 값(0~1). 서버가 정해서 같은 Payload가 클라로 가므로 서버/클라가 같은 섹션을 재생
	const FGameplayEffectContextHandle& Context = Data.EffectSpec.GetContext();

	FGameplayEventData Payload;
	Payload.EventTag       = HitEventTag;
	Payload.Instigator     = Context.GetOriginalInstigator();
	Payload.Target         = ASC->GetAvatarActor();
	Payload.OptionalObject = Context.GetEffectCauser();
	Payload.EventMagnitude = FMath::FRand();
	Payload.ContextHandle  = Context;
	ASC->HandleGameplayEvent(HitEventTag, &Payload);
}

void ULB_AttributeSet::SendDeathEvent(const FGameplayEffectModCallbackData& Data)
{
	UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();

	FGameplayEventData Payload;
	Payload.EventTag   = TAG_Event_Death;
	Payload.Instigator = Data.EffectSpec.GetContext().GetOriginalInstigator();
	Payload.Target     = ASC->GetAvatarActor();
	ASC->HandleGameplayEvent(TAG_Event_Death, &Payload);   // → GA_Death
}
