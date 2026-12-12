#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "AscDialogueParticipant.generated.h"

class UAscDialogueData;

UINTERFACE(meta=(CannotImplementInterfaceInBlueprint))
class ASCENDENCIA_API UAscDialogueParticipant : public UInterface
{
	GENERATED_BODY()
};

class ASCENDENCIA_API IAscDialogueParticipant
{
	GENERATED_BODY()
public:
	// A null asset means this actor cannot talk right now.
	virtual UAscDialogueData* GetAvailableDialogue() const = 0;
	virtual const FText& GetDialoguePrompt() const = 0;
	virtual FVector GetInteractionLocation() const = 0;
	virtual float GetDialogueDistance() const = 0;

	bool CanTalkFrom(const FVector& Feet) const
	{
		return FVector::DistSquared(Feet, GetInteractionLocation()) <= FMath::Square(GetDialogueDistance());
	}
};
