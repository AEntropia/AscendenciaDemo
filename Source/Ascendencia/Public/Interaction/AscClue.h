#pragma once

#include "GameFramework/Actor.h"
#include "Interaction/SelectableInterface.h"
#include "AscClue.generated.h"

class UBoxComponent;

UCLASS()
class ASCENDENCIA_API AAscClue : public AActor, public ISelectableInterface
{
	GENERATED_BODY()
public:
	AAscClue();
	virtual void HighlightActor() override;
	virtual void UnHighlightActor() override;
	bool CanInspectFrom(const FVector& Feet) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Clue")
	FName ClueId;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Clue")
	FText Prompt;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Clue", meta=(MultiLine=true))
	FText Observation;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Clue", meta=(ClampMin="20", Units="cm"))
	float InspectionDistance = 150.f;
protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Clue")
	TObjectPtr<UBoxComponent> ClickArea;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Clue")
	TObjectPtr<UStaticMeshComponent> ClueMesh;
};
