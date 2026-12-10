#pragma once

#include "GameFramework/Actor.h"
#include "Interaction/SelectableInterface.h"
#include "AscSecretPassage.generated.h"

class USceneComponent;
class UStaticMeshComponent;

UCLASS()
class ASCENDENCIA_API AAscSecretPassage : public AActor, public ISelectableInterface
{
	GENERATED_BODY()

public:
	AAscSecretPassage();

	virtual void Tick(float DeltaTime) override;
	virtual void HighlightActor() override;
	virtual void UnHighlightActor() override;

	bool IsOpened() const { return bOpened; }
	FVector GetInteractionLocation() const;
	bool CanInteractFrom(const FVector& Feet) const;
	void Open();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passage")
	FName RequiredClueId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passage")
	FText Prompt;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passage", meta = (MultiLine = true))
	FText OpenObservation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passage", meta = (ClampMin = "50", Units = "cm"))
	float InteractionDistance = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passage")
	FVector OpenOffset = FVector(0.f, 140.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passage")
	FRotator OpenRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Passage", meta = (ClampMin = "0.05", Units = "s"))
	float MoveDuration = 0.8f;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Passage")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Passage")
	TObjectPtr<UStaticMeshComponent> PassageMesh;

private:
	bool bOpened = false;
	bool bMoving = false;
	float MoveElapsed = 0.f;
	FVector ClosedRelativeLocation = FVector::ZeroVector;
	FRotator ClosedRelativeRotation = FRotator::ZeroRotator;
};
