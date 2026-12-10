#include "UI/Widget/AscClueMessage.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"

TSharedRef<SWidget> UAscClueMessage::RebuildWidget()
{
	if (!WidgetTree->RootWidget)
	{
		UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
		WidgetTree->RootWidget = Panel;
		Panel->SetBrushColor(FLinearColor(0.025f, 0.022f, 0.018f, 0.94f));
		Panel->SetPadding(FMargin(14, 8));
		Label = WidgetTree->ConstructWidget<UTextBlock>();
		Label->SetWrapTextAt(480.f);
		Panel->SetContent(Label);
	}
	return Super::RebuildWidget();
}

void UAscClueMessage::ShowText(const FText& Text)
{
	Label->SetText(Text);
	SetVisibility(Text.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}
