// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Character/AscBaseCharacter.h"
#include "Interaction/SelectableInterface.h"
#include "AscEnemy.generated.h"

class UEnemyHealthBarController;
class UWidgetComponent;

/**
 * 
 */
UCLASS()
class ASCENDENCIA_API AAscEnemy : public AAscBaseCharacter, public ISelectableInterface
{
	GENERATED_BODY()
	
public:
	AAscEnemy();
	virtual void HighlightActor() override;
	virtual void UnHighlightActor() override;
	void CustomDepthOn();
	void CustomDepthOff();
	void WeaponsConstruction();
	
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void InitAbilityActorInfo() override;
	virtual void OnDeath() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "UI")
	TObjectPtr<UWidgetComponent> HealthBarComponent;

	UPROPERTY(Transient)
	TObjectPtr<UEnemyHealthBarController> HealthBarController;

	void InitHealthBar();
};
