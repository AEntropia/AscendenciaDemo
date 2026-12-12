#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/SelectableInterface.h"
#include "Dialogue/AscDialogueParticipant.h"
#include "AscNPC.generated.h"

class UBoxComponent;
class USkeletalMeshComponent;
class UAscDialogueData;

UCLASS()
class ASCENDENCIA_API AAscNPC : public AActor, public ISelectableInterface, public IAscDialogueParticipant
{
	GENERATED_BODY()
public:
	AAscNPC();
	virtual void HighlightActor() override;
	virtual void UnHighlightActor() override;
	virtual UAscDialogueData* GetAvailableDialogue() const override { return Dialogue; }
	virtual const FText& GetDialoguePrompt() const override { return Prompt; }
	virtual float GetDialogueDistance() const override { return InteractionDistance; }
	virtual FVector GetInteractionLocation() const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue")
	TObjectPtr<UAscDialogueData> Dialogue;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue")
	FText Prompt;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue", meta=(ClampMin="50", Units="cm"))
	float InteractionDistance = 150.f;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="NPC")
	TObjectPtr<USkeletalMeshComponent> NPCSkeletalMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="NPC")
	TObjectPtr<UBoxComponent> ClickArea;
};
