// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Character/AscBaseCharacter.h"
#include "Interaction/SelectableInterface.h"
#include "Dialogue/AscDialogueParticipant.h"
#include "AscCompanion.generated.h"

/**
 * 
 */
UCLASS()
class ASCENDENCIA_API AAscCompanion : public AAscBaseCharacter, public ISelectableInterface, public IAscDialogueParticipant
{
	GENERATED_BODY()
	
public:
	AAscCompanion();
	virtual UAscDialogueData* GetAvailableDialogue() const override;
	virtual const FText& GetDialoguePrompt() const override { return Prompt; }
	virtual FVector GetInteractionLocation() const override { return GetNavAgentLocation(); }
	virtual float GetDialogueDistance() const override { return InteractionDistance; }

	virtual void HighlightActor() override;
	virtual void UnHighlightActor() override;
	void CustomDepthOn();
	void CustomDepthOff();
	void WeaponsConstruction();
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue")
	TObjectPtr<UAscDialogueData> Dialogue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue")
	FText Prompt;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue", meta=(ClampMin="50", Units="cm"))
	float InteractionDistance = 150.f;

	virtual void BeginPlay() override;
	virtual void InitAbilityActorInfo() override;
};
