#include "Combat/AscCombatEncounter.h"

#include "AbilitySystem/AscAttributeSet.h"
#include "Character/AscEnemy.h"
#include "Character/AscPlayerCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace
{
	bool IsCombatantAlive(const AAscBaseCharacter* Character)
	{
		const UAscAttributeSet* Attributes = IsValid(Character) ? Cast<UAscAttributeSet>(Character->GetAttributeSet()) : nullptr;
		return Attributes && Attributes->GetHealth() > 0.f;
	}
}

void AAscCombatEncounter::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority() && bStartOnPlay)
	{
		TurnTimer = GetWorldTimerManager().SetTimerForNextTick(this, &AAscCombatEncounter::StartLocalPlayerEncounter);
	}
}

void AAscCombatEncounter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	FinishEncounter();
	Super::EndPlay(EndPlayReason);
}

void AAscCombatEncounter::StartLocalPlayerEncounter()
{
	StartEncounter(Cast<AAscPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)));
}

bool AAscCombatEncounter::StartEncounter(AAscPlayerCharacter* Player)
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
	StartTurn(0);
	return true;
}

AAscBaseCharacter* AAscCombatEncounter::GetActiveCharacter() const
{
	return Participants.IsValidIndex(ActiveIndex) ? Participants[ActiveIndex].Get() : nullptr;
}

bool AAscCombatEncounter::EndTurn()
{
	if (ActiveIndex != 0 || bMoving || bResolvingAttack)
	{
		return false;
	}
	AdvanceTurn();
	return true;
}

void AAscCombatEncounter::StartTurn(int32 Index)
{
	ActiveIndex = Index;
	ActionPoints = StartingActionPoints;
	RemainingMovement = StartingMovementPoints * CentimetersPerMovementPoint;
	if (Index != 0)
	{
		// Enemies pass until they have turn-based AI.
		TurnTimer = GetWorldTimerManager().SetTimerForNextTick(this, &AAscCombatEncounter::AdvanceTurn);
	}
	BroadcastBudget();
}

void AAscCombatEncounter::AdvanceTurn()
{
	if (ActiveIndex == INDEX_NONE)
	{
		return;
	}
	if (IsCombatantAlive(Participants[0]))
	{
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
	FinishEncounter();
}

void AAscCombatEncounter::FinishEncounter()
{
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
	bResolvingAttack = false;
	bMoving = false;
	if (bWasActive)
	{
		BroadcastBudget();
	}
}

bool AAscCombatEncounter::CanAttack(const AActor& Attacker, const AActor& Target, int32 Cost) const
{
	const AAscBaseCharacter* Combatant = Cast<AAscBaseCharacter>(&Target);
	return ActiveIndex == 0 && GetActiveCharacter() == &Attacker && !bMoving && !bResolvingAttack &&
		ActionPoints >= Cost && IsCombatantAlive(Combatant) && Combatant->GetCombatEncounter() == this;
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
		return;
	}
	for (int32 Index = 1; Index < Participants.Num(); ++Index)
	{
		if (IsCombatantAlive(Participants[Index]))
		{
			BroadcastBudget();
			return;
		}
	}
	FinishEncounter();
}

bool AAscCombatEncounter::CanMove(const AActor& Mover, double PathLength) const
{
	return ActiveIndex == 0 && GetActiveCharacter() == &Mover && !bMoving && !bResolvingAttack &&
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
