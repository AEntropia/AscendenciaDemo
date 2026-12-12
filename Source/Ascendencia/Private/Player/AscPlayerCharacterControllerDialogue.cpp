#include "Player/AscPlayerCharacterController.h"
#include "Character/AscPlayerCharacter.h"
#include "Dialogue/AscDialogueData.h"
#include "Dialogue/AscDialogueParticipant.h"
#include "Interaction/SelectableInterface.h"
#include "NavigationSystem.h"
#include "UI/Widget/AscDialogueWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogAscDialogue, Log, All);

static UAscDialogueData* AvailableDialogue(AActor* Actor)
{
	const auto* Participant = Cast<IAscDialogueParticipant>(Actor);
	return Participant ? Participant->GetAvailableDialogue() : nullptr;
}

bool AAscPlayerCharacterController::CanExploreForDialogue() const
{
	const AAscPlayerCharacter* ControlledCharacter = Cast<AAscPlayerCharacter>(GetPawn());
	return IsLocalController() && ControlledCharacter && !ControlledCharacter->IsDead() && !ControlledCharacter->GetCombatEncounter();
}

void AAscPlayerCharacterController::RequestDialogue(AActor* NPC)
{
	const auto* Participant = Cast<IAscDialogueParticipant>(NPC);
	UAscDialogueData* Data = Participant && IsValid(NPC) ? Participant->GetAvailableDialogue() : nullptr;
	if (!CanExploreForDialogue() || IsDialogueActive() || IsMoveInputIgnored() || !Data || NPC == GetPawn())
	{
		return;
	}
	FString Error;
	if (!DialogueWidgetClass || !Data->Validate(Error))
	{
		UE_LOG(LogAscDialogue, Warning, TEXT("Cannot start dialogue: %s"),
			DialogueWidgetClass ? *Error : TEXT("Assign DialogueWidgetClass in the player controller Blueprint."));
		ShowStatusMessage(NSLOCTEXT("AscDialogue", "ConfigurationError", "Diálogo não configurado. Confira o Output Log."));
		return;
	}

	CancelTrackedMove();
	StopMovement();
	Observation = FText::GetEmpty();
	AAscPlayerCharacter* ControlledCharacter = CastChecked<AAscPlayerCharacter>(GetPawn());
	const FVector Start = ControlledCharacter->GetNavAgentLocation();
	if (Participant->CanTalkFrom(Start))
	{
		BeginDialogueIfInReach(*NPC);
		return;
	}
	UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const ANavigationData* NavData = Navigation ? Navigation->GetNavDataForProps(ControlledCharacter->GetNavAgentPropertiesRef(), Start) : nullptr;
	if (!NavData)
	{
		return;
	}
	const FVector Center = Participant->GetInteractionLocation();
	const FVector NearSide = (Start - Center).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	for (float Angle : {0.f, 45.f, -45.f, 90.f, -90.f, 135.f, -135.f, 180.f})
	{
		const FVector Point = Center + NearSide.RotateAngleAxis(Angle, FVector::UpVector) * Participant->GetDialogueDistance() * 0.75f;
		FNavLocation Goal;
		if (!Navigation->ProjectPointToNavigation(Point, Goal, NavigationProjectionExtent, NavData) ||
			!Participant->CanTalkFrom(Goal.Location))
		{
			continue;
		}
		FPathFindingQuery Query(ControlledCharacter, *NavData, Start, Goal.Location);
		Query.SetAllowPartialPaths(false);
		FAIMoveRequest Move(Goal.Location);
		Move.SetAcceptanceRadius(3.f);
		Move.SetReachTestIncludesAgentRadius(false);
		if (StartTrackedMove(Move, Navigation->FindPathSync(Query), nullptr))
		{
			PendingDialogueNPC = NPC;
			return;
		}
	}
	ShowStatusMessage(NSLOCTEXT("AscDialogue", "NoPath", "Não há caminho até esse personagem."));
}

void AAscPlayerCharacterController::BeginDialogueIfInReach(AActor& NPC)
{
	const AAscPlayerCharacter* ControlledCharacter = Cast<AAscPlayerCharacter>(GetPawn());
	const auto* Participant = Cast<IAscDialogueParticipant>(&NPC);
	UAscDialogueData* Data = Participant ? Participant->GetAvailableDialogue() : nullptr;
	if (!CanExploreForDialogue() || IsDialogueActive() || !Data ||
		!Participant->CanTalkFrom(ControlledCharacter->GetNavAgentLocation()))
	{
		return;
	}
	FString Error;
	if (!DialogueWidgetClass || !Data->Validate(Error))
	{
		return;
	}
	UAscDialogueWidget* Widget = CreateWidget<UAscDialogueWidget>(this, DialogueWidgetClass);
	if (!Widget || !Widget->HasRequiredControls())
	{
		UE_LOG(LogAscDialogue, Warning, TEXT("Dialogue WBP requires SpeakerText, DialogueText, ChoicesBox and CloseButton."));
		ShowStatusMessage(NSLOCTEXT("AscDialogue", "WidgetError", "Confira os componentes do WBP de diálogo."));
		return;
	}
	CancelTrackedMove();
	StopMovement();
	OnCameraPanFinished();
	OnCameraRotateFinished();
	if (ISelectableInterface* Hover = Cast<ISelectableInterface>(HoveredActor.Get()))
	{
		Hover->UnHighlightActor();
	}
	HoveredActor.Reset();
	Observation = FText::GetEmpty();
	ClearStatusMessage();

	DialogueWidget = Widget;
	ActiveDialogue = Data;
	ActiveDialogueNPC = &NPC;
	CurrentDialogueNode = ActiveDialogue->StartNodeId;
	SetIgnoreMoveInput(true);
	DialogueWidget->SetIsFocusable(true);
	DialogueWidget->AddToViewport(100);
	FInputModeUIOnly InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetWidgetToFocus(DialogueWidget->TakeWidget());
	SetInputMode(InputMode);
	bShowMouseCursor = true;
	DialogueWidget->ShowNode(*ActiveDialogue->FindNode(CurrentDialogueNode), *this);
}

void AAscPlayerCharacterController::ChooseDialogueOption(FName SourceNodeId, int32 ChoiceIndex)
{
	if (!IsDialogueActive())
	{
		return;
	}
	if (!CanExploreForDialogue() || AvailableDialogue(ActiveDialogueNPC.Get()) != ActiveDialogue)
	{
		EndDialogue();
		return;
	}
	const FAscDialogueNode* Node = ActiveDialogue->FindNode(CurrentDialogueNode);
	if (!Node || SourceNodeId != CurrentDialogueNode || !Node->Choices.IsValidIndex(ChoiceIndex))
	{
		return;
	}
	const FAscDialogueChoice& Choice = Node->Choices[ChoiceIndex];
	if (!Choice.RequiredClueId.IsNone() && !HasDiscoveredClue(Choice.RequiredClueId))
	{
		return;
	}
	if (Choice.NextNodeId.IsNone())
	{
		EndDialogue();
		return;
	}
	const FAscDialogueNode* NextNode = ActiveDialogue->FindNode(Choice.NextNodeId);
	if (!NextNode)
	{
		EndDialogue();
		return;
	}
	CurrentDialogueNode = NextNode->Id;
	DialogueWidget->ShowNode(*NextNode, *this);
}

void AAscPlayerCharacterController::EndDialogue()
{
	if (!IsDialogueActive())
	{
		return;
	}
	ActiveDialogue = nullptr;
	ActiveDialogueNPC.Reset();
	CurrentDialogueNode = NAME_None;
	if (DialogueWidget)
	{
		DialogueWidget->RemoveFromParent();
		DialogueWidget = nullptr;
	}
	SetIgnoreMoveInput(false);
	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);
	bShowMouseCursor = true;
}

void AAscPlayerCharacterController::UpdateDialogueState()
{
	if (PendingDialogueNPC.IsStale() || (PendingDialogueNPC.IsValid() &&
		(!CanExploreForDialogue() || !AvailableDialogue(PendingDialogueNPC.Get()))))
	{
		CancelTrackedMove();
	}
	if (IsDialogueActive() && (!CanExploreForDialogue() || AvailableDialogue(ActiveDialogueNPC.Get()) != ActiveDialogue ||
		!DialogueWidget || !DialogueWidget->IsInViewport()))
	{
		EndDialogue();
	}
}
