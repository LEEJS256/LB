// Fill out your copyright notice in the Description page of Project Settings.


#include "Controller/LB_MonsterAIController.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Character/Monster/LB_MeleeMonster.h"
#include "Character/Monster/LB_MonsterBase.h"
#include "Component/LB_MeleeHitboxComponent.h"
#include "Components/StateTreeAIComponent.h"
#include "EngineUtils.h"
#include "GAS/Attribute/LB_AttributeSet.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameMode/LB_GameMode.h"
#include "LB.h"
#include "StateTree.h"
#include "TimerManager.h"
#include "Utility/LB_NativeGameplayTag.h"

ALB_MonsterAIController::ALB_MonsterAIController()
{
	StateTreeAIComponent = CreateDefaultSubobject<UStateTreeAIComponent>(TEXT("StateTreeAIComponent"));
	// 시작은 TryStartCombatLogic에서만 수행
	StateTreeAIComponent->SetStartLogicAutomatically(false);
	BrainComponent = StateTreeAIComponent;

	// AAIController::OnPossess의 암묵적인 Brain 시작 비활성화
	bStartAILogicOnPossess = false;
}

void ALB_MonsterAIController::BeginPlay()
{
	Super::BeginPlay();

	TryStartCombatLogic();
}

void ALB_MonsterAIController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindDeathTagEvent();
	UnbindSurvivingDamageEvent();
	StopCombatLogic(TEXT("Controller EndPlay"));
	ResetAwarenessLifecycle();

	Super::EndPlay(EndPlayReason);
}

void ALB_MonsterAIController::OnPossess(APawn* InPawn)
{
	// 재Possess 시 이전 Pawn ASC 구독과 예약 시작 해제
	UnbindDeathTagEvent();
	UnbindSurvivingDamageEvent();
	GetWorldTimerManager().ClearTimer(StartRetryHandle);
	// 교체 시 이전 Pawn의 인식 상태와 배회 원점 폐기
	ResetAwarenessLifecycle();

	Super::OnPossess(InPawn);

	StartRetryCount = 0;
	TryStartCombatLogic();
}

void ALB_MonsterAIController::OnUnPossess()
{
	UnbindDeathTagEvent();
	UnbindSurvivingDamageEvent();
	StopCombatLogic(TEXT("UnPossess"));
	ResetAwarenessLifecycle();
	// 다음 Possess에서 다시 시작할 수 있도록 초기화
	bCombatLogicStarted = false;
	StartRetryCount = 0;

	Super::OnUnPossess();
}

void ALB_MonsterAIController::TryStartCombatLogic()
{
	// 재시도 예약 중 직접 호출된 경우 중복 예약 방지
	GetWorldTimerManager().ClearTimer(StartRetryHandle);

	if (bCombatLogicStarted || !HasAuthority() || !HasActorBegunPlay())
	{
		return;
	}

	if (!StateTreeAIComponent || !CombatStateTree)
	{
		UE_LOG(LogLB, Warning, TEXT("[%s] CombatStateTree가 지정되지 않아 AI Logic을 시작하지 않음"), *GetName());
		return;
	}

	ALB_MonsterBase* Monster = Cast<ALB_MonsterBase>(GetPawn());
	if (!Monster)
	{
		return;
	}

	// Possess가 Pawn BeginPlay보다 먼저 온 경우 다음 틱에 다시 확인
	if (!IsMonsterReady(Monster))
	{
		ScheduleStartRetry();
		return;
	}

	// ASC 준비 이후 구독. 이미 사망한 경우도 같은 정리 경로 사용
	BindDeathTagEvent(Monster->GetAbilitySystemComponent());

	// 생존 피해 구독도 같은 준비 시점에 연결. 이미 사망이면 HandleMonsterDeath에서 해제된다
	BindSurvivingDamageEvent(Monster->GetAttributeSet());

	if (Monster->IsDead())
	{
		HandleMonsterDeath();
		return;
	}

	// 시작 직전 배회 원점을 한 번 저장하고 인식 판정을 연다. StartLogic 내부 첫 Enter부터 사용 가능
	if (!bAwarenessReady)
	{
		WanderOrigin = Monster->GetActorLocation();
		bAwarenessReady = true;
	}

	if (StateTreeAIComponent->IsRunning())
	{
		bCombatLogicStarted = true;
		return;
	}

	StateTreeAIComponent->SetStateTree(CombatStateTree);
	StateTreeAIComponent->StartLogic();
	bCombatLogicStarted = StateTreeAIComponent->IsRunning();

	if (!bCombatLogicStarted)
	{
		UE_LOG(LogLB, Warning, TEXT("[%s] StateTree Logic 시작 실패: %s"), *GetName(), *GetNameSafe(CombatStateTree));
	}
}

namespace
{
	bool HasPositiveHealth(const UAbilitySystemComponent* ASC)
	{
		return ASC
			&& ASC->HasAttributeSetForAttribute(ULB_AttributeSet::GetHealthAttribute())
			&& ASC->GetNumericAttribute(ULB_AttributeSet::GetHealthAttribute()) > 0.f;
	}
}

AActor* ALB_MonsterAIController::GetCombatTarget() const
{
	// Engaged의 현재 유효 대상만 노출. 내부 검증은 GetCombatTarget을 다시 호출하지 않는다
	if (AwarenessPhase != ELB_AwarenessPhase::Engaged)
	{
		return nullptr;
	}

	const ALB_GameMode* GameMode = nullptr;
	const ALB_MonsterBase* Monster = GetAwareMonster(GameMode);
	APawn* Target = Cast<APawn>(TargetActor.Get());
	return (Monster && IsValidAwarenessCandidate(Monster, GameMode, Target)) ? Target : nullptr;
}

void ALB_MonsterAIController::SetCombatTarget(AActor* NewTarget)
{
	if (!HasAuthority())
	{
		return;
	}

	// 타깃만 해제. 전투 참여 단계는 유지되어 다음 Refresh에서 재선정된다
	if (!NewTarget)
	{
		TargetActor.Reset();
		return;
	}

	if (NewTarget == this || NewTarget == GetPawn())
	{
		return;
	}

	// Alert 동안에는 외부 타깃을 받지 않는다
	if (AwarenessPhase != ELB_AwarenessPhase::Engaged)
	{
		return;
	}

	const ALB_GameMode* GameMode = nullptr;
	const ALB_MonsterBase* Monster = GetAwareMonster(GameMode);
	APawn* NewPawn = Cast<APawn>(NewTarget);
	if (!Monster || !IsValidAwarenessCandidate(Monster, GameMode, NewPawn))
	{
		return;
	}

	TargetActor = NewPawn;
}

ELB_AwarenessPhase ALB_MonsterAIController::RefreshAwareness()
{
	const ALB_GameMode* GameMode = nullptr;
	ALB_MonsterBase* Monster = GetAwareMonster(GameMode);
	if (!Monster)
	{
		// 비서버·미준비·사망·방 비활성은 Passive로 초기화
		ResetAwareness();
		return ELB_AwarenessPhase::Passive;
	}

	if (AwarenessPhase == ELB_AwarenessPhase::Passive)
	{
		const FLB_MonsterAwarenessSettings Settings = Monster->GetAwarenessSettings();
		if (Settings.SightRadius > 0.f)
		{
			const double SightRadiusSq = FMath::Square(static_cast<double>(Settings.SightRadius));
			if (APawn* Seen = FindBestAwarenessCandidate(Monster, GameMode, SightRadiusSq))
			{
				TryAlert(Seen, ELB_AwarenessSource::Sight);
			}
		}

		if (AwarenessPhase == ELB_AwarenessPhase::Passive)
		{
			return ELB_AwarenessPhase::Passive;
		}
		// 지연 0이면 같은 Refresh에서 바로 승격되도록 Alert 처리로 이어간다
	}

	if (AwarenessPhase == ELB_AwarenessPhase::Alert)
	{
		APawn* Candidate = AwarenessCandidate.Get();
		if (!IsValidAwarenessCandidate(Monster, GameMode, Candidate))
		{
			// 같은 방 전체에서 거리 제한 없이 재선정. 만료 시각은 유지
			Candidate = FindBestAwarenessCandidate(Monster, GameMode, -1.0);
			if (!Candidate)
			{
				ResetAwareness();
				return ELB_AwarenessPhase::Passive;
			}
			AwarenessCandidate = Candidate;
		}

		if (GetWorld()->GetTimeSeconds() < AlertExpireTime)
		{
			return ELB_AwarenessPhase::Alert;
		}

		AwarenessPhase = ELB_AwarenessPhase::Engaged;
		AwarenessCandidate.Reset();
		SetCombatTarget(Candidate);
		return ELB_AwarenessPhase::Engaged;
	}

	// Engaged: 사거리·이동 결과와 무관하게 유지. 대상 무효 시에만 재선정
	APawn* Target = Cast<APawn>(TargetActor.Get());
	if (!IsValidAwarenessCandidate(Monster, GameMode, Target))
	{
		Target = FindBestAwarenessCandidate(Monster, GameMode, -1.0);
		if (!Target)
		{
			ResetAwareness();
			return ELB_AwarenessPhase::Passive;
		}
		SetCombatTarget(Target);
	}

	return ELB_AwarenessPhase::Engaged;
}

bool ALB_MonsterAIController::TryAlert(APawn* Player, ELB_AwarenessSource Source)
{
	if (!Player)
	{
		return false;
	}

	const ALB_GameMode* GameMode = nullptr;
	ALB_MonsterBase* Monster = GetAwareMonster(GameMode);
	if (!Monster)
	{
		return false;
	}

	// 최초 유효 입력만 수락. 중복·Relay 입력은 시간 연장이나 후보 교체를 하지 않는다
	if (AwarenessPhase != ELB_AwarenessPhase::Passive)
	{
		return false;
	}

	if (!IsValidAwarenessCandidate(Monster, GameMode, Player))
	{
		return false;
	}

	const FLB_MonsterAwarenessSettings Settings = Monster->GetAwarenessSettings();

	// Sight만 인식 반경 제한(경계 포함). Damage·Relay는 거리 제한 없음
	if (Source == ELB_AwarenessSource::Sight)
	{
		if (Settings.SightRadius <= 0.f)
		{
			return false;
		}

		const double SightRadiusSq = FMath::Square(static_cast<double>(Settings.SightRadius));
		if (FVector::DistSquared2D(Monster->GetActorLocation(), Player->GetActorLocation()) > SightRadiusSq)
		{
			return false;
		}
	}

	const FVector2D Delay = (Source == ELB_AwarenessSource::Relay) ? Settings.RelayDelay : Settings.DirectDelay;
	const double DelaySeconds = FMath::FRandRange(static_cast<double>(Delay.X), static_cast<double>(Delay.Y));

	// 전파 전에 상태를 먼저 확정해 재진입 입력을 막는다
	AwarenessPhase = ELB_AwarenessPhase::Alert;
	AwarenessCandidate = Player;
	AlertExpireTime = GetWorld()->GetTimeSeconds() + FMath::Max(0.0, DelaySeconds);
	TargetActor.Reset();

	if (Source != ELB_AwarenessSource::Relay)
	{
		RelayAlertToAllies(Monster, GameMode, Player, Settings.AllyRadius);
	}

	return true;
}

FVector ALB_MonsterAIController::GetWanderOrigin() const
{
	if (bAwarenessReady)
	{
		return WanderOrigin;
	}

	const APawn* ControlledPawn = GetPawn();
	return ControlledPawn ? ControlledPawn->GetActorLocation() : FVector::ZeroVector;
}

bool ALB_MonsterAIController::CanPatrol() const
{
	if (AwarenessPhase != ELB_AwarenessPhase::Passive)
	{
		return false;
	}

	const ALB_GameMode* GameMode = nullptr;
	return GetAwareMonster(GameMode) != nullptr;
}

ALB_MonsterBase* ALB_MonsterAIController::GetAwareMonster(const ALB_GameMode*& OutGameMode) const
{
	OutGameMode = nullptr;

	if (!bAwarenessReady || !HasAuthority())
	{
		return nullptr;
	}

	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client)
	{
		return nullptr;
	}

	ALB_MonsterBase* Monster = Cast<ALB_MonsterBase>(GetPawn());
	if (!IsMonsterReady(Monster) || Monster->IsDead() || !HasPositiveHealth(Monster->GetAbilitySystemComponent()))
	{
		return nullptr;
	}

	const ALB_GameMode* GameMode = World->GetAuthGameMode<ALB_GameMode>();
	if (!GameMode || !GameMode->IsMonsterRoomActive(Monster))
	{
		return nullptr;
	}

	OutGameMode = GameMode;
	return Monster;
}

bool ALB_MonsterAIController::IsValidAwarenessCandidate(const ALB_MonsterBase* Monster, const ALB_GameMode* GameMode, const APawn* CandidatePawn) const
{
	if (!Monster || !GameMode || !IsValid(CandidatePawn))
	{
		return false;
	}

	// 호스트·원격 PC 공통 검사
	const APlayerController* PC = Cast<APlayerController>(CandidatePawn->GetController());
	if (!PC || PC->GetPawn() != CandidatePawn)
	{
		return false;
	}

	const APlayerState* PS = PC->PlayerState;
	if (!IsValid(PS))
	{
		return false;
	}

	if (!GameMode->IsPlayerInMonsterRoom(Monster, PC))
	{
		return false;
	}

	const UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(CandidatePawn);
	if (!ASC || !ASC->HasMatchingGameplayTag(TAG_Team_Player) || ASC->HasMatchingGameplayTag(TAG_State_Death))
	{
		return false;
	}

	return HasPositiveHealth(ASC);
}

APawn* ALB_MonsterAIController::FindBestAwarenessCandidate(const ALB_MonsterBase* Monster, const ALB_GameMode* GameMode, double MaxDistSq) const
{
	UWorld* World = GetWorld();
	if (!Monster || !GameMode || !World)
	{
		return nullptr;
	}

	const FVector MonsterLocation = Monster->GetActorLocation();

	APawn* BestPawn = nullptr;
	double BestDistSq = TNumericLimits<double>::Max();
	int32 BestPlayerId = TNumericLimits<int32>::Max();

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		if (!PC)
		{
			continue;
		}

		APawn* PlayerPawn = PC->GetPawn();
		if (!IsValidAwarenessCandidate(Monster, GameMode, PlayerPawn))
		{
			continue;
		}

		const double DistSq = FVector::DistSquared2D(MonsterLocation, PlayerPawn->GetActorLocation());
		if (MaxDistSq >= 0.0 && DistSq > MaxDistSq)
		{
			continue;
		}

		const int32 PlayerId = PC->PlayerState->GetPlayerId();

		// 동거리면 낮은 PlayerId 우선
		const bool bTie = FMath::IsNearlyEqual(DistSq, BestDistSq, UE_KINDA_SMALL_NUMBER);
		const bool bCloser = DistSq < BestDistSq && !bTie;
		const bool bTieWin = bTie && PlayerId < BestPlayerId;
		if (!BestPawn || bCloser || bTieWin)
		{
			BestPawn = PlayerPawn;
			BestDistSq = DistSq;
			BestPlayerId = PlayerId;
		}
	}

	return BestPawn;
}

void ALB_MonsterAIController::RelayAlertToAllies(ALB_MonsterBase* Monster, const ALB_GameMode* GameMode, APawn* Player, float AllyRadius)
{
	UWorld* World = GetWorld();
	if (!Monster || !GameMode || !Player || !World || AllyRadius <= 0.f)
	{
		return;
	}

	const double AllyRadiusSq = FMath::Square(static_cast<double>(AllyRadius));
	const FVector SenderLocation = Monster->GetActorLocation();
	const ULevel* SenderLevel = Monster->GetLevel();

	// 발견 순간의 수신자를 먼저 확정한 뒤 한 번만 전달
	TArray<TWeakObjectPtr<ALB_MonsterAIController>> Receivers;
	for (TActorIterator<ALB_MonsterBase> It(World); It; ++It)
	{
		ALB_MonsterBase* Other = *It;
		if (!IsValid(Other) || Other == Monster || Other->GetLevel() != SenderLevel || Other->IsDead())
		{
			continue;
		}

		const UAbilitySystemComponent* OtherASC = Other->GetAbilitySystemComponent();
		if (!OtherASC || !OtherASC->HasMatchingGameplayTag(TAG_Team_Monster) || !HasPositiveHealth(OtherASC))
		{
			continue;
		}

		if (!GameMode->IsMonsterRoomActive(Other))
		{
			continue;
		}

		if (FVector::DistSquared2D(SenderLocation, Other->GetActorLocation()) > AllyRadiusSq)
		{
			continue;
		}

		ALB_MonsterAIController* OtherAI = Cast<ALB_MonsterAIController>(Other->GetController());
		if (OtherAI && OtherAI != this)
		{
			Receivers.Add(OtherAI);
		}
	}

	// 수신자가 자신의 방과 후보를 다시 검증한다. Relay는 재전파하지 않는다
	for (const TWeakObjectPtr<ALB_MonsterAIController>& Receiver : Receivers)
	{
		if (ALB_MonsterAIController* ReceiverAI = Receiver.Get())
		{
			ReceiverAI->TryAlert(Player, ELB_AwarenessSource::Relay);
		}
	}
}

void ALB_MonsterAIController::ResetAwareness()
{
	AwarenessPhase = ELB_AwarenessPhase::Passive;
	AwarenessCandidate.Reset();
	AlertExpireTime = 0.0;
	TargetActor.Reset();
}

void ALB_MonsterAIController::ResetAwarenessLifecycle()
{
	ResetAwareness();
	WanderOrigin = FVector::ZeroVector;
	bAwarenessReady = false;
}

void ALB_MonsterAIController::NotifyPlayerAvailable(UWorld* World)
{
	if (!World || World->GetNetMode() == NM_Client)
	{
		return;
	}

	for (TActorIterator<ALB_MonsterAIController> It(World); It; ++It)
	{
		ALB_MonsterAIController* AIController = *It;
		if (AIController->bCombatLogicStarted && AIController->StateTreeAIComponent && AIController->StateTreeAIComponent->IsRunning())
		{
			AIController->StateTreeAIComponent->SendStateTreeEvent(TAG_Event_AI_PlayerAvailable);
		}
	}
}

bool ALB_MonsterAIController::IsMonsterReady(const ALB_MonsterBase* Monster) const
{
	if (!Monster || !Monster->HasActorBegunPlay())
	{
		return false;
	}

	const UAbilitySystemComponent* ASC = Monster->GetAbilitySystemComponent();
	return ASC && ASC->AbilityActorInfo.IsValid() && ASC->GetAvatarActor() == Monster;
}

void ALB_MonsterAIController::ScheduleStartRetry()
{
	if (StartRetryCount >= MaxStartRetryCount)
	{
		UE_LOG(LogLB, Warning, TEXT("[%s] 몬스터 초기화 대기 %d틱 초과로 AI Logic 시작 재시도 중단"), *GetName(), MaxStartRetryCount);
		return;
	}

	++StartRetryCount;
	StartRetryHandle = GetWorldTimerManager().SetTimerForNextTick(
		FTimerDelegate::CreateUObject(this, &ThisClass::OnStartRetryTick));
}

void ALB_MonsterAIController::OnStartRetryTick()
{
	StartRetryHandle.Invalidate();
	TryStartCombatLogic();
}

void ALB_MonsterAIController::StopCombatLogic(const FString& Reason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StartRetryHandle);
	}

	if (StateTreeAIComponent && StateTreeAIComponent->IsRunning())
	{
		StateTreeAIComponent->StopLogic(Reason);
	}

	StopMovement();
}

void ALB_MonsterAIController::BindDeathTagEvent(UAbilitySystemComponent* ASC)
{
	if (!HasAuthority() || !ASC)
	{
		return;
	}

	if (DeathTagBoundASC.Get() == ASC && DeathTagHandle.IsValid())
	{
		return;
	}

	UnbindDeathTagEvent();

	DeathTagHandle = ASC->RegisterGameplayTagEvent(TAG_State_Death, EGameplayTagEventType::NewOrRemoved)
		.AddUObject(this, &ThisClass::OnDeathTagChanged);
	DeathTagBoundASC = ASC;
}

void ALB_MonsterAIController::UnbindDeathTagEvent()
{
	if (UAbilitySystemComponent* ASC = DeathTagBoundASC.Get())
	{
		if (DeathTagHandle.IsValid())
		{
			ASC->RegisterGameplayTagEvent(TAG_State_Death, EGameplayTagEventType::NewOrRemoved)
				.Remove(DeathTagHandle);
		}
	}

	DeathTagHandle.Reset();
	DeathTagBoundASC.Reset();
}

void ALB_MonsterAIController::BindSurvivingDamageEvent(ULB_AttributeSet* AttributeSet)
{
	if (!HasAuthority() || !AttributeSet)
	{
		return;
	}

	if (SurvivingDamageBoundSet.Get() == AttributeSet && SurvivingDamageHandle.IsValid())
	{
		return;
	}

	UnbindSurvivingDamageEvent();

	SurvivingDamageHandle = AttributeSet->OnSurvivingDamage.AddUObject(this, &ThisClass::HandleSurvivingDamage);
	SurvivingDamageBoundSet = AttributeSet;
}

void ALB_MonsterAIController::UnbindSurvivingDamageEvent()
{
	if (ULB_AttributeSet* AttributeSet = SurvivingDamageBoundSet.Get())
	{
		if (SurvivingDamageHandle.IsValid())
		{
			AttributeSet->OnSurvivingDamage.Remove(SurvivingDamageHandle);
		}
	}

	SurvivingDamageHandle.Reset();
	SurvivingDamageBoundSet.Reset();
}

void ALB_MonsterAIController::HandleSurvivingDamage(const FGameplayEffectContextHandle& Context)
{
	if (!HasAuthority())
	{
		return;
	}

	// 원시전자만 사용. EffectCauser(투사체 등)는 타깃 후보로 삼지 않는다
	APawn* Attacker = nullptr;

	// 1) 원시전자 ASC의 Avatar Pawn
	if (const UAbilitySystemComponent* InstigatorASC = Context.GetOriginalInstigatorAbilitySystemComponent())
	{
		Attacker = Cast<APawn>(InstigatorASC->GetAvatarActor());
	}

	AActor* OriginalInstigator = Context.GetOriginalInstigator();

	// 2) 원시전자 PlayerState의 현재 Pawn
	if (!Attacker)
	{
		if (const APlayerState* InstigatorPS = Cast<APlayerState>(OriginalInstigator))
		{
			Attacker = InstigatorPS->GetPawn();
		}
	}

	// 3) 직접 Pawn
	if (!Attacker)
	{
		Attacker = Cast<APawn>(OriginalInstigator);
	}

	if (!Attacker || Attacker == GetPawn())
	{
		return;
	}

	// 플레이어·같은 방·생존 검증은 TryAlert가 수행한다
	TryAlert(Attacker, ELB_AwarenessSource::Damage);
}

void ALB_MonsterAIController::OnDeathTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	if (NewCount > 0)
	{
		HandleMonsterDeath();
	}
}

void ALB_MonsterAIController::HandleMonsterDeath()
{
	if (!HasAuthority())
	{
		return;
	}

	StopMovement();
	ResetAwareness();
	// 사망 후 피해 인식 입력 차단
	UnbindSurvivingDamageEvent();

	ALB_MeleeMonster* MeleeMonster = Cast<ALB_MeleeMonster>(GetPawn());
	if (!MeleeMonster)
	{
		return;
	}

	// 몬스터 근접 공격 Spec만 취소. 그 외 Ability는 건드리지 않음
	if (UAbilitySystemComponent* ASC = MeleeMonster->GetAbilitySystemComponent())
	{
		const FGameplayAbilitySpecHandle AttackHandle = MeleeMonster->FindMeleeAttackSpecHandle();
		if (AttackHandle.IsValid())
		{
			ASC->CancelAbilityHandle(AttackHandle);
		}
	}

	if (ULB_MeleeHitboxComponent* Hitbox = MeleeMonster->GetMeleeHitbox())
	{
		Hitbox->ForceEndHitWindow();
	}
}
