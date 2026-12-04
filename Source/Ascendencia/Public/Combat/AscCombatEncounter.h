#pragma once

#include "GameFramework/Actor.h"
#include "AscCombatEncounter.generated.h"

class AAscBaseCharacter;
class AAscEnemy;
class AAscPlayerCharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FAscTurnBudgetChanged, AAscBaseCharacter*, ActiveCharacter,
	int32, ActionPoints, float, MovementPoints);

UCLASS()
class ASCENDENCIA_API AAscCombatEncounter : public AActor
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool StartEncounter(AAscPlayerCharacter* Player);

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

	bool CanAttack(const AActor& Attacker, const AActor& Target, int32 Cost) const;
	bool BeginAttack(const AActor& Attacker, const AActor& Target, int32 Cost);
	void FinishAttack(int32 Cost, bool bCommitted);
	bool CanMove(const AActor& Mover, double PathLength) const;
	bool BeginMove(const AActor& Mover, double PathLength);
	bool ConsumeMovement(double Distance);
	void FinishMove();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(EditInstanceOnly, Category = "Encounter")
	TArray<TObjectPtr<AAscEnemy>> Enemies;

	UPROPERTY(EditInstanceOnly, Category = "Encounter")
	bool bStartOnPlay = false;

	UPROPERTY(EditAnywhere, Category = "Turn", meta = (ClampMin = "0"))
	int32 StartingActionPoints = 2;

	UPROPERTY(EditAnywhere, Category = "Turn", meta = (ClampMin = "0"))
	int32 StartingMovementPoints = 5;

	UPROPERTY(EditAnywhere, Category = "Turn", meta = (ClampMin = "1", Units = "cm"))
	float CentimetersPerMovementPoint = 150.f;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AAscBaseCharacter>> Participants;

	int32 ActiveIndex = INDEX_NONE;
	int32 ActionPoints = 0;
	double RemainingMovement = 0.0;
	bool bResolvingAttack = false;
	bool bMoving = false;
	FTimerHandle TurnTimer;

	void StartLocalPlayerEncounter();
	void StartTurn(int32 Index);
	void AdvanceTurn();
	void FinishEncounter();
	void BroadcastBudget();
};
