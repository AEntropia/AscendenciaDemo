#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "AscDialogueChoiceWidget.generated.h"

class UButton;
class UTextBlock;

UCLASS()
class ASCENDENCIA_API UAscDialogueChoiceWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	bool Setup(FName NodeId, int32 ChoiceIndex, const FText& Text);

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UButton> ChoiceButton;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> ChoiceText;

private:
	FName SourceNodeId;
	// Keep the data asset index even when an earlier choice is hidden.
	int32 Index = INDEX_NONE;

	UFUNCTION()
	void SelectChoice();
};
