#include "UI/Widget/AscDialogueChoiceWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Player/AscPlayerCharacterController.h"

void UAscDialogueChoiceWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// Existing dialogue windows can still show choices before a WBP is assigned.
	if (GetClass() == StaticClass())
	{
		ChoiceButton = WidgetTree->ConstructWidget<UButton>();
		ChoiceText = WidgetTree->ConstructWidget<UTextBlock>();
		ChoiceButton->SetContent(ChoiceText);
		WidgetTree->RootWidget = ChoiceButton;
	}
	if (ChoiceButton)
	{
		ChoiceButton->OnClicked.AddUniqueDynamic(this, &UAscDialogueChoiceWidget::SelectChoice);
	}
}

bool UAscDialogueChoiceWidget::Setup(FName NodeId, int32 ChoiceIndex, const FText& Text)
{
	if (!ensureMsgf(ChoiceButton && ChoiceText, TEXT("Dialogue choice requires ChoiceButton and ChoiceText")))
	{
		return false;
	}
	SourceNodeId = NodeId;
	Index = ChoiceIndex;
	ChoiceText->SetText(Text);
	ChoiceText->SetAutoWrapText(true);
	return true;
}

void UAscDialogueChoiceWidget::SelectChoice()
{
	if (AAscPlayerCharacterController* Controller = Cast<AAscPlayerCharacterController>(GetOwningPlayer()))
	{
		Controller->ChooseDialogueOption(SourceNodeId, Index);
	}
}
