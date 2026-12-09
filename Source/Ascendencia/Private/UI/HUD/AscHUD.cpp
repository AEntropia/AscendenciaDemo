// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/HUD/AscHUD.h"
#include "Combat/AscCombatEncounter.h"
#include "UI/Widget/AscDefeatWidget.h"
#include "Components/Button.h"
#include "GameFramework/PlayerController.h"
#include "UI/Widget/AscUserWidget.h"
#include "UI/WidgetController/OverlayWidgetController.h"

UOverlayWidgetController* AAscHUD::GetOverlayWidgetController(const FWidgetControllerParams& WCParams)
{
	if (OverlayWidgetController == nullptr)
	{
		OverlayWidgetController = NewObject<UOverlayWidgetController>(this, OverlayWidgetControllerClass);
		OverlayWidgetController->SetWidgetControllerParams(WCParams);
		OverlayWidgetController->BindCallbacksToDependencies();
		
		return OverlayWidgetController;
	}
	return OverlayWidgetController;
}

void AAscHUD::InitOverlay(APlayerController* PC, APlayerState* PS, UAbilitySystemComponent* ASC, UAttributeSet* AS)
{
	if (OverlayWidget && OverlayWidget->IsInViewport())
	{
		return;
	}
	checkf(OverlayWidgetClass, TEXT("Overlay Widget Class uninitialized, fill out BP_AuraHUD"))
	checkf(OverlayWidgetControllerClass, TEXT("Overlay Widget Controller Class uninitialized, fill out BP_AuraHUD"))
	
	UUserWidget* Widget = CreateWidget<UUserWidget>(PC, OverlayWidgetClass);
	
	OverlayWidget = Cast<UAscUserWidget>(Widget);
	
	const FWidgetControllerParams WidgetControllerParams(PC, PS, ASC, AS);
	UOverlayWidgetController* WidgetController = GetOverlayWidgetController(WidgetControllerParams);
	
	OverlayWidget->SetWidgetController(WidgetController);
	WidgetController->BroadcastInitialValues();
	
	Widget->AddToViewport();
}

void AAscHUD::HandleEncounterFinished(EAscEncounterResult Result)
{
	if (OverlayWidget)
	{
		OverlayWidget->RemoveFromParent();
		OverlayWidget = nullptr;
	}
	APlayerController* PC = GetOwningPlayerController();
	if (Result != EAscEncounterResult::Defeat || DefeatWidget || !PC || !PC->IsLocalController())
	{
		return;
	}
	DefeatWidget = CreateWidget<UAscDefeatWidget>(PC, UAscDefeatWidget::StaticClass());
	DefeatWidget->AddToViewport(100);
	PC->StopMovement();
	PC->bShowMouseCursor = true;
	FInputModeUIOnly Input;
	Input.SetWidgetToFocus(DefeatWidget->GetRetryButton()->TakeWidget());
	PC->SetInputMode(Input);
	DefeatWidget->GetRetryButton()->SetUserFocus(PC);
}
