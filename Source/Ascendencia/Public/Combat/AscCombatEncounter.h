#pragma once

#include "GameFramework/Actor.h"
#include "AITypes.h"
#include "AscCombatEncounter.generated.h"

class AAscBaseCharacter;
class AAscEnemy;
class AAscPlayerCharacter;
class UPathFollowingComponent;

UENUM(BlueprintType)
enum class EAscEncounterResult : uint8
{
	Victory,
	Defeat
};

UENUM(BlueprintType)
enum class EAscEncounterEntryMode : uint8
{
	Normal,
	PlayerSurprise
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAscEncounterFinished, EAscEncounterResult, Result);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FAscTurnBudgetChanged, AAscBaseCharacter*, ActiveCharacter,
	int32, ActionPoints, float, MovementPoints);

UCLASS()
class ASCENDENCIA_API AAscCombatEncounter : public AActor
{
	GENERATED_BODY()

public:
	AAscCombatEncounter();
	virtual void Tick(float DeltaSeconds) override;
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool StartEncounter(AAscPlayerCharacter* Player);

	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool StartEncounterWithMode(AAscPlayerCharacter* Player, EAscEncounterEntryMode EntryMode);

	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool EndTurn();

	UFUNCTION(BlueprintPure, Category = "Combat")
	AAscBaseCharacter* GetActiveCharacter() const;

	UFUNCTION(BlueprintPure, Category = "Combat")
	int32 GetActionPoints() const { return ActionPoints; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetMovementPoints() const { return RemainingMovement / CentimetersPerMovementPoint; }

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FAscTurnBudgetChanged OnTurnBudgetChanged;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FAscEncounterFinished OnEncounterFinished;

	void HandleCombatantDeath();

	bool CanAttack(const AActor& Attacker, const AActor& Target, int32 Cost) const;
	bool BeginAttack(const AActor& Attacker, const AActor& Target, int32 Cost);
	void FinishAttack(int32 Cost, bool bCommitted);
	bool CanMove(const AActor& Mover, double PathLength) const;
	bool BeginMove(const AActor& Mover, double PathLength);
	bool ConsumeMovement(double Distance);
	void FinishMove();

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(EditInstanceOnly, Category = "Encounter")
	TArray<TObjectPtr<AAscEnemy>> Enemies;

	UPROPERTY(EditAnywhere, Category = "Turn", meta = (ClampMin = "1", Units = "cm"))
	float CentimetersPerMovementPoint = 150.f;

	UPROPERTY(EditAnywhere, Category = "Turn", meta = (ClampMin = "0", Units = "s"))
	float SurpriseTurnDelay = 0.9f;

	UPROPERTY(EditAnywhere, Category = "Turn")
	FText EnemySurprisedMessage = NSLOCTEXT("AscCombat", "EnemySurprised", "O inimigo está surpreso!");

	UPROPERTY(Transient)
	TArray<TObjectPtr<AAscBaseCharacter>> Participants;

	int32 ActiveIndex = INDEX_NONE;
	int32 ActionPoints = 0;
	double RemainingMovement = 0.0;
	int32 BonusPlayerTurns = 0;
	bool bResolvingAttack = false;
	bool bMoving = false;
	bool bWaitingForSurpriseTurn = false;
	FTimerHandle TurnTimer;
	TWeakObjectPtr<UPathFollowingComponent> EnemyPathFollowing;
	FAIRequestID EnemyMoveId = FAIRequestID::InvalidRequest;
	FVector LastEnemyLocation = FVector::ZeroVector;

	bool HasLivingEnemy() const;
	void StartTurn(int32 Index);
	void ResumeSurpriseTurn();
	void AdvanceTurn();
	void PlayEnemyTurn();
	void StopEnemyApproach();
	void ResolveEnemyAttack();
	void FinishEncounter(EAscEncounterResult Result);
	void ClearEncounter();
	void BroadcastBudget();
};
