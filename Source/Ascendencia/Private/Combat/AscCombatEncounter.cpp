#include "Combat/AscCombatEncounter.h"

#include "AbilitySystem/AscAttributeSet.h"
#include "AbilitySystem/Abilities/AscBasicAttackAbility.h"
#include "AIController.h"
#include "Combat/CombatApproach.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "Character/AscEnemy.h"
#include "Character/AscPlayerCharacter.h"
#include "GameFramework/PlayerController.h"
#include "Player/AscPlayerCharacterController.h"
#include "UI/HUD/AscHUD.h"
#include "TimerManager.h"

namespace
{
	bool IsCombatantAlive(const AAscBaseCharacter* Character)
	{
		const UAscAttributeSet* Attributes = IsValid(Character) ? Cast<UAscAttributeSet>(Character->GetAttributeSet()) : nullptr;
		return Attributes && !Character->IsDead() && Attributes->GetHealth() > 0.f;
	}
}

AAscCombatEncounter::AAscCombatEncounter()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
}

void AAscCombatEncounter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearEncounter();
	Super::EndPlay(EndPlayReason);
}

bool AAscCombatEncounter::StartEncounter(AAscPlayerCharacter* Player)
{
	return StartEncounterWithMode(Player, EAscEncounterEntryMode::Normal);
}

bool AAscCombatEncounter::StartEncounterWithMode(AAscPlayerCharacter* Player, EAscEncounterEntryMode EntryMode)
{
	if (!HasAuthority() || ActiveIndex != INDEX_NONE || !IsCombatantAlive(Player) || Player->GetCombatEncounter())
	{
		return false;
	}

	Participants.Add(Player);
	for (AAscEnemy* Enemy : Enemies)
	{
		if (IsCombatantAlive(Enemy) && !Enemy->GetCombatEncounter())
		{
			Participants.AddUnique(Enemy);
		}
	}
	if (Participants.Num() == 1)
	{
		Participants.Reset();
		return false;
	}

	if (AController* Controller = Player->GetController())
	{
		Controller->StopMovement();
	}
	for (AAscBaseCharacter* Character : Participants)
	{
		Character->SetCombatEncounter(this);
	}
	if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
	{
		if (AAscHUD* HUD = Cast<AAscHUD>(PC->GetHUD()))
		{
			OnEncounterFinished.AddUniqueDynamic(HUD, &AAscHUD::HandleEncounterFinished);
			HUD->InitOverlay(PC, PC->PlayerState, Player->GetAbilitySystemComponent(), Player->GetAttributeSet());
		}
	}
	BonusPlayerTurns = (EntryMode == EAscEncounterEntryMode::PlayerSurprise) ? 1 : 0;
	bWaitingForSurpriseTurn = false;
	StartTurn(0);
	return true;
}

AAscBaseCharacter* AAscCombatEncounter::GetActiveCharacter() const
{
	return Participants.IsValidIndex(ActiveIndex) ? Participants[ActiveIndex].Get() : nullptr;
}

bool AAscCombatEncounter::EndTurn()
{
	if (ActiveIndex != 0 || bMoving || bResolvingAttack || bWaitingForSurpriseTurn)
	{
		return false;
	}
	AdvanceTurn();
	return true;
}

bool AAscCombatEncounter::HasLivingEnemy() const
{
	for (int32 Index = 1; Index < Participants.Num(); ++Index)
	{
		if (IsCombatantAlive(Participants[Index]))
		{
			return true;
		}
	}
	return false;
}

void AAscCombatEncounter::StartTurn(int32 Index)
{
	ActiveIndex = Index;
	const UAscAttributeSet* Attributes = CastChecked<UAscAttributeSet>(GetActiveCharacter()->GetAttributeSet());
	ActionPoints = FMath::Max(0, FMath::FloorToInt(Attributes->GetActionPointsPerTurn()));
	RemainingMovement = FMath::Max(0.f, Attributes->GetMovementPointsPerTurn()) * CentimetersPerMovementPoint;
	if (Index != 0)
	{
		TurnTimer = GetWorldTimerManager().SetTimerForNextTick(this, &AAscCombatEncounter::PlayEnemyTurn);
	}
	BroadcastBudget();
}

void AAscCombatEncounter::ResumeSurpriseTurn()
{
	bWaitingForSurpriseTurn = false;
	if (ActiveIndex == INDEX_NONE || !Participants.IsValidIndex(0))
	{
		return;
	}
	if (!IsCombatantAlive(Participants[0]))
	{
		FinishEncounter(EAscEncounterResult::Defeat);
		return;
	}
	if (!HasLivingEnemy())
	{
		FinishEncounter(EAscEncounterResult::Victory);
		return;
	}
	StartTurn(0);
}

void AAscCombatEncounter::AdvanceTurn()
{
	if (ActiveIndex == INDEX_NONE)
	{
		return;
	}
	if (IsCombatantAlive(Participants[0]))
	{
		if (ActiveIndex == 0 && BonusPlayerTurns > 0 && HasLivingEnemy())
		{
			--BonusPlayerTurns;
			bWaitingForSurpriseTurn = true;
			if (AAscPlayerCharacterController* PC = Cast<AAscPlayerCharacterController>(Participants[0]->GetController()))
			{
				PC->ShowStatusMessage(EnemySurprisedMessage, 2.5f);
			}
			if (SurpriseTurnDelay > 0.f)
			{
				GetWorldTimerManager().SetTimer(
					TurnTimer, this, &AAscCombatEncounter::ResumeSurpriseTurn, SurpriseTurnDelay, false);
			}
			else
			{
				ResumeSurpriseTurn();
			}
			return;
		}
		for (int32 Step = 1; Step <= Participants.Num(); ++Step)
		{
			const int32 Index = (ActiveIndex + Step) % Participants.Num();
			if (IsCombatantAlive(Participants[Index]) && (Index != 0 || ActiveIndex != 0))
			{
				StartTurn(Index);
				return;
			}
		}
	}
	FinishEncounter(IsCombatantAlive(Participants[0]) ? EAscEncounterResult::Victory : EAscEncounterResult::Defeat);
}

void AAscCombatEncounter::PlayEnemyTurn()
{
	if (ActiveIndex <= 0)
	{
		return;
	}
	AAscBaseCharacter* Enemy = GetActiveCharacter();
	AAscBaseCharacter* Target = Participants[0];
	if (IsCombatantAlive(Enemy) && IsCombatantAlive(Target) && CanMove(*Enemy, 0.0))
	{
		const UAscBasicAttackAbility* Ability = Enemy->GetBasicAttackAbilityDefaults();
		const AAIController* AI = Cast<AAIController>(Enemy->GetController());
		UPathFollowingComponent* Following = AI ? AI->GetPathFollowingComponent() : nullptr;
		if (Ability && !Ability->IsTargetInRange(*Enemy, *Target) && Following && Following->IsPathFollowingAllowed())
		{
			const bool bStarted = TryApproachCombatTarget(*Enemy, *Target, Ability->GetAttackRange(), FVector(50, 50, 150),
				[this, Following, Enemy](const FAIMoveRequest& Move, const FPathFindingResult& Path)
				{
					if (!BeginMove(*Enemy, 0.0))
					{
						return false;
					}
					EnemyMoveId = Following->RequestMove(Move, Path.Path);
					if (!EnemyMoveId.IsValid())
					{
						FinishMove();
						return false;
					}
					EnemyPathFollowing = Following;
					LastEnemyLocation = Enemy->GetActorLocation();
					SetActorTickEnabled(true);
					return true;
				});
			if (bStarted)
			{
				return;
			}
		}
	}
	ResolveEnemyAttack();
}

void AAscCombatEncounter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AAscBaseCharacter* Enemy = GetActiveCharacter();
	if (!EnemyMoveId.IsValid())
	{
		return;
	}
	if (IsCombatantAlive(Enemy) && IsCombatantAlive(Participants[0]))
	{
		const FVector Location = Enemy->GetActorLocation();
		const bool bHasMovement = ConsumeMovement(FVector::Distance(Location, LastEnemyLocation));
		LastEnemyLocation = Location;
		const UAscBasicAttackAbility* Ability = Enemy->GetBasicAttackAbilityDefaults();
		UPathFollowingComponent* Following = EnemyPathFollowing.Get();
		if (bHasMovement && Ability && !Ability->IsTargetInRange(*Enemy, *Participants[0]) &&
			Following && Following->GetCurrentRequestId() == EnemyMoveId && Following->GetStatus() == EPathFollowingStatus::Moving)
		{
			return;
		}
	}
	StopEnemyApproach();
	ResolveEnemyAttack();
}

void AAscCombatEncounter::StopEnemyApproach()
{
	if (EnemyMoveId.IsValid())
	{
		if (UPathFollowingComponent* Following = EnemyPathFollowing.Get())
		{
			Following->AbortMove(*this, FPathFollowingResultFlags::ForcedScript, EnemyMoveId);
		}
		EnemyMoveId = FAIRequestID::InvalidRequest;
		EnemyPathFollowing.Reset();
		FinishMove();
		SetActorTickEnabled(false);
	}
}

void AAscCombatEncounter::ResolveEnemyAttack()
{
	AAscBaseCharacter* Enemy = GetActiveCharacter();
	if (IsCombatantAlive(Enemy) && IsCombatantAlive(Participants[0]))
	{
		Enemy->SendBasicAttackEvent(*Participants[0]);
	}
	// An animated attack will release the turn in FinishAttack.
	if (!bResolvingAttack && ActiveIndex > 0 && GetActiveCharacter() == Enemy)
	{
		AdvanceTurn();
	}
}

void AAscCombatEncounter::FinishEncounter(EAscEncounterResult Result)
{
	ClearEncounter();
	OnEncounterFinished.Broadcast(Result);
}

void AAscCombatEncounter::ClearEncounter()
{
	StopEnemyApproach();
	GetWorldTimerManager().ClearTimer(TurnTimer);
	for (AAscBaseCharacter* Character : Participants)
	{
		if (IsValid(Character))
		{
			Character->SetCombatEncounter(nullptr);
		}
	}
	const bool bWasActive = ActiveIndex != INDEX_NONE;
	Participants.Reset();
	ActiveIndex = INDEX_NONE;
	ActionPoints = 0;
	RemainingMovement = 0.0;
	BonusPlayerTurns = 0;
	bResolvingAttack = false;
	bMoving = false;
	bWaitingForSurpriseTurn = false;
	if (bWasActive)
	{
		BroadcastBudget();
	}
}

bool AAscCombatEncounter::CanAttack(const AActor& Attacker, const AActor& Target, int32 Cost) const
{
	const AAscBaseCharacter* Combatant = Cast<AAscBaseCharacter>(&Target);
	return GetActiveCharacter() == &Attacker && IsCombatantAlive(GetActiveCharacter()) && !bMoving && !bResolvingAttack &&
		!bWaitingForSurpriseTurn && ActionPoints >= Cost && IsCombatantAlive(Combatant) && Combatant->GetCombatEncounter() == this &&
		((ActiveIndex == 0) != (Combatant == Participants[0]));
}

bool AAscCombatEncounter::BeginAttack(const AActor& Attacker, const AActor& Target, int32 Cost)
{
	if (!CanAttack(Attacker, Target, Cost))
	{
		return false;
	}
	bResolvingAttack = true;
	ActionPoints -= Cost;
	return true;
}

void AAscCombatEncounter::FinishAttack(int32 Cost, bool bCommitted)
{
	bResolvingAttack = false;
	if (!bCommitted)
	{
		ActionPoints += Cost;
	}
	HandleCombatantDeath();
	if (ActiveIndex > 0)
	{
		AdvanceTurn();
	}
	else if (ActiveIndex == 0)
	{
		BroadcastBudget();
	}
}

void AAscCombatEncounter::HandleCombatantDeath()
{
	if (bResolvingAttack || ActiveIndex == INDEX_NONE)
	{
		return;
	}
	if (!IsCombatantAlive(Participants[0]))
	{
		FinishEncounter(EAscEncounterResult::Defeat);
		return;
	}
	for (int32 Index = 1; Index < Participants.Num(); ++Index)
	{
		if (IsCombatantAlive(Participants[Index]))
		{
			return;
		}
	}
	FinishEncounter(EAscEncounterResult::Victory);
}

bool AAscCombatEncounter::CanMove(const AActor& Mover, double PathLength) const
{
	return GetActiveCharacter() == &Mover && !bMoving && !bResolvingAttack && !bWaitingForSurpriseTurn &&
		RemainingMovement > 0.0 && PathLength <= RemainingMovement;
}

bool AAscCombatEncounter::BeginMove(const AActor& Mover, double PathLength)
{
	if (!CanMove(Mover, PathLength))
	{
		return false;
	}
	bMoving = true;
	return true;
}

bool AAscCombatEncounter::ConsumeMovement(double Distance)
{
	if (!bMoving)
	{
		return false;
	}
	if (Distance > 0.0)
	{
		RemainingMovement = FMath::Max(0.0, RemainingMovement - Distance);
		BroadcastBudget();
	}
	return RemainingMovement > 0.0;
}

void AAscCombatEncounter::FinishMove()
{
	bMoving = false;
}

void AAscCombatEncounter::BroadcastBudget()
{
	OnTurnBudgetChanged.Broadcast(GetActiveCharacter(), GetActionPoints(), GetMovementPoints());
}
