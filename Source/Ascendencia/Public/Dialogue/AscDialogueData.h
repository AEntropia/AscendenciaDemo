#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "AscDialogueData.generated.h"

USTRUCT(BlueprintType)
struct FAscDialogueChoice
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText Text;

	// None ends the conversation.
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName NextNodeId;

	// None makes this choice available without a clue.
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName RequiredClueId;
};

USTRUCT(BlueprintType)
struct FAscDialogueNode
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText Speaker;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(MultiLine=true))
	FText Text;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(TitleProperty="Text"))
	TArray<FAscDialogueChoice> Choices;
};

UCLASS(BlueprintType)
class ASCENDENCIA_API UAscDialogueData : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue")
	FName StartNodeId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue", meta=(TitleProperty="Id"))
	TArray<FAscDialogueNode> Nodes;

	const FAscDialogueNode* FindNode(FName Id) const;
	bool Validate(FString& Error) const;
};
