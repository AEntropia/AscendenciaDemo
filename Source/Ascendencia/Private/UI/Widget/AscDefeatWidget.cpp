#include "UI/Widget/AscDefeatWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Kismet/GameplayStatics.h"

TSharedRef<SWidget> UAscDefeatWidget::RebuildWidget()
{
	if (!WidgetTree->RootWidget)
	{
		UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
		WidgetTree->RootWidget = Background;
		Background->SetBrushColor(FLinearColor(0.02f, 0.015f, 0.015f, 0.85f));
		Background->SetHorizontalAlignment(HAlign_Center);
		Background->SetVerticalAlignment(VAlign_Center);

		UVerticalBox* Panel = WidgetTree->ConstructWidget<UVerticalBox>();
		Background->SetContent(Panel);
		UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>();
		Title->SetText(NSLOCTEXT("AscCombat", "DefeatTitle", "Você foi derrotado"));
		auto Font = Title->GetFont();
		Font.Size = 32;
		Title->SetFont(Font);
		Panel->AddChildToVerticalBox(Title)->SetPadding(FMargin(0.f, 0.f, 0.f, 24.f));

		RetryButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("RetryButton"));
		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
		Label->SetText(NSLOCTEXT("AscCombat", "RetryLabel", "Tentar novamente"));
		Label->SetColorAndOpacity(FSlateColor(FLinearColor::Black));
		RetryButton->SetContent(Label);
		Panel->AddChildToVerticalBox(RetryButton)->SetHorizontalAlignment(HAlign_Center);
		RetryButton->OnClicked.AddDynamic(this, &UAscDefeatWidget::Retry);
	}
	return Super::RebuildWidget();
}

void UAscDefeatWidget::Retry()
{
	if (RetryButton->GetIsEnabled())
	{
		RetryButton->SetIsEnabled(false);
		const FString MapName = UGameplayStatics::GetCurrentLevelName(this, true);
		UGameplayStatics::OpenLevel(this, FName(*MapName));
	}
}
