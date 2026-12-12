#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "AscDialogueWidget.generated.h"

class UTextBlock;
class UVerticalBox;
class AAscPlayerCharacterController;
struct FAscDialogueNode;

class UAscDialogueChoiceWidget;

UCLASS(Abstract)
class ASCENDENCIA_API UAscDialogueWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	bool HasRequiredControls() const;
	void ShowNode(const FAscDialogueNode& Node, AAscPlayerCharacterController& Controller);
protected:
	virtual void NativeOnInitialized() override;

	// Leave unset to use a simple native button.
	UPROPERTY(EditDefaultsOnly, Category="Dialogue")
	TSubclassOf<UAscDialogueChoiceWidget> ChoiceWidgetClass;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> SpeakerText;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> DialogueText;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UVerticalBox> ChoicesBox;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UButton> CloseButton;
private:
	UFUNCTION()
	void CloseDialogue();
};
