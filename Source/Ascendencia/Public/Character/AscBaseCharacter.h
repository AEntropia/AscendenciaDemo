#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "AscBaseCharacter.generated.h"

class UAbilitySystemComponent;
class UAttributeSet;
class AAscCombatEncounter;
class UAscBasicAttackAbility;

UENUM(BlueprintType)
enum class EAscLifeState : uint8
{
	Alive,
	Dead
};

UCLASS(Abstract)
class ASCENDENCIA_API AAscBaseCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AAscBaseCharacter();
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	UAttributeSet* GetAttributeSet() const {return AttributeSet;}
	AAscCombatEncounter* GetCombatEncounter() const;
	void SetCombatEncounter(AAscCombatEncounter* Encounter);
	const UAscBasicAttackAbility* GetBasicAttackAbilityDefaults() const;
	UAnimMontage* GetBasicAttackMontage() const { return BasicAttackMontage; }
	void SendBasicAttackEvent(AAscBaseCharacter& Target);
	void Die();
	bool IsDead() const { return LifeState == EAscLifeState::Dead; }

protected:
	virtual void BeginPlay() override;
	virtual void OnDeath();

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Combat")
	EAscLifeState LifeState = EAscLifeState::Alive;
	void InitializeTurnAttributes();
	void GrantBasicAttack();

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TSubclassOf<UAscBasicAttackAbility> BasicAttackAbilityClass;

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UAnimMontage> BasicAttackMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Turn", meta = (ClampMin = "0"))
	int32 BaseActionPointsPerTurn = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Turn", meta = (ClampMin = "0"))
	float BaseMovementPointsPerTurn = 5.f;
	
	UPROPERTY(EditAnywhere, Category = "Combat")
	TObjectPtr<UStaticMeshComponent> LeftWeaponMesh;
	
	
	UPROPERTY(EditAnywhere, Category = "Combat")
	TObjectPtr<UStaticMeshComponent> RightWeaponMesh;
	
	UPROPERTY()
    TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;
    
    UPROPERTY();
    TObjectPtr<UAttributeSet> AttributeSet;
	
	virtual void InitAbilityActorInfo();

private:
	TWeakObjectPtr<AAscCombatEncounter> CombatEncounter;
};
