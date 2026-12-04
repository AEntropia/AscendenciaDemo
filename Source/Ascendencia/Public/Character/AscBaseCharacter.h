#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "AscBaseCharacter.generated.h"

class UAbilitySystemComponent;
class UAttributeSet;
class AAscCombatEncounter;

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

protected:
	virtual void BeginPlay() override;
	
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
