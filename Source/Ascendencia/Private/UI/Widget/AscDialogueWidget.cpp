#include "UI/Widget/AscDialogueWidget.h"
#include "UI/Widget/AscDialogueChoiceWidget.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Dialogue/AscDialogueData.h"
#include "Player/AscPlayerCharacterController.h"

void UAscDialogueWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (CloseButton)
	{
		CloseButton->OnClicked.AddUniqueDynamic(this, &UAscDialogueWidget::CloseDialogue);
	}
}

bool UAscDialogueWidget::HasRequiredControls() const
{
	return SpeakerText && DialogueText && ChoicesBox && CloseButton;
}

void UAscDialogueWidget::ShowNode(const FAscDialogueNode& Node, AAscPlayerCharacterController& Controller)
{
	SpeakerText->SetText(Node.Speaker);
	DialogueText->SetText(Node.Text);
	for (UWidget* Child : ChoicesBox->GetAllChildren())
	{
		Child->SetIsEnabled(false);
	}
	ChoicesBox->ClearChildren();
	const TSubclassOf<UAscDialogueChoiceWidget> RowClass = ChoiceWidgetClass
		? ChoiceWidgetClass.Get() : UAscDialogueChoiceWidget::StaticClass();
	for (int32 Index = 0; Index < Node.Choices.Num(); ++Index)
	{
		const FAscDialogueChoice& Choice = Node.Choices[Index];
		if (!Choice.RequiredClueId.IsNone() && !Controller.HasDiscoveredClue(Choice.RequiredClueId))
		{
			continue;
		}
		UAscDialogueChoiceWidget* Row = CreateWidget<UAscDialogueChoiceWidget>(&Controller, RowClass);
		if (Row && Row->Setup(Node.Id, Index, Choice.Text))
		{
			ChoicesBox->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.f, 4.f));
		}
	}
	CloseButton->SetKeyboardFocus();
}

void UAscDialogueWidget::CloseDialogue()
{
	if (AAscPlayerCharacterController* Controller = Cast<AAscPlayerCharacterController>(GetOwningPlayer()))
	{
		Controller->EndDialogue();
	}
}
