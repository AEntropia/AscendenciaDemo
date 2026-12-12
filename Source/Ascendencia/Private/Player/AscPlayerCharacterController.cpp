// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/AscPlayerCharacterController.h"
#include "AbilitySystem/Abilities/AscBasicAttackAbility.h"
#include "Character/AscEnemy.h"
#include "Character/AscPlayerCharacter.h"
#include "Combat/AscCombatEncounter.h"
#include "Combat/CombatApproach.h"
#include "AI/Navigation/NavigationTypes.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "Engine/EngineTypes.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "Player/AscCRPGCameraRig.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "InputActionValue.h"
#include "Interaction/SelectableInterface.h"
#include "Interaction/AscClue.h"
#include "Dialogue/AscDialogueParticipant.h"
#include "Interaction/AscSecretPassage.h"
#include "TimerManager.h"
#include "UI/Widget/AscClueMessage.h"

DEFINE_LOG_CATEGORY_STATIC(LogAscendenciaInput, Log, All);

AAscPlayerCharacterController::AAscPlayerCharacterController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
	bAutoManageActiveCameraTarget = false;
	CameraRigClass = AAscCRPGCameraRig::StaticClass();
	PathFollowingComponent = CreateDefaultSubobject<UPathFollowingComponent>(TEXT("PathFollowingComponent"));
	EndTurnAction = CreateDefaultSubobject<UInputAction>(TEXT("EndTurnAction"));
	EndTurnAction->bConsumeInput = false;
	CombatMappingContext = CreateDefaultSubobject<UInputMappingContext>(TEXT("CombatMappingContext"));
	CombatMappingContext->MapKey(EndTurnAction, EKeys::SpaceBar);
}

void AAscPlayerCharacterController::BeginPlay()
{
	Super::BeginPlay();
	
	if (!IsLocalController())
	{
		return;
	}

	PathFollowingComponent->Initialize();
	PathFollowingComponent->OnRequestFinished.AddUObject(this, &AAscPlayerCharacterController::OnTrackedMoveFinished);
	
	CreateCameraRig();
	
	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);
	
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	if (!LocalPlayer)
	{
		return;
	}
	
	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
	
	if (!InputSubsystem)
	{
		UE_LOG(LogAscendenciaInput, Error, TEXT("Enhanced Input subsystem is unavailable."));
		return;
	}

	if (!GameplayMappingContext)
	{
		UE_LOG(LogAscendenciaInput, Error, TEXT("Assign GameplayMappingContext in the controller Blueprint."));
		return;
	}
	
	InputSubsystem->AddMappingContext(GameplayMappingContext, 0);
	InputSubsystem->AddMappingContext(CombatMappingContext, 0);
	
}

void AAscPlayerCharacterController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent);

	if (!EnhancedInputComponent)
	{
		UE_LOG(LogAscendenciaInput, Error, TEXT("Expected an EnhancedInputComponent."));
		return;
	}

	EnhancedInputComponent->BindAction(EndTurnAction, ETriggerEvent::Started, this, &AAscPlayerCharacterController::EndCombatTurn);

	if (!ClickMoveAction || !CameraPanAction || !CameraFocusAction || !CameraZoomAction || !CameraRotateHoldAction || !CameraRotateAction)
	{
		UE_LOG(LogAscendenciaInput, Error, TEXT("Assign all input actions in the controller Blueprint."));
		return;
	}

	EnhancedInputComponent->BindAction(ClickMoveAction, ETriggerEvent::Started, this, &AAscPlayerCharacterController::OnGameplayClickStarted);

	EnhancedInputComponent->BindAction(CameraPanAction, ETriggerEvent::Triggered, this, &AAscPlayerCharacterController::OnCameraPanTriggered);

	EnhancedInputComponent->BindAction(CameraPanAction, ETriggerEvent::Completed, this, &AAscPlayerCharacterController::OnCameraPanFinished);

	EnhancedInputComponent->BindAction(CameraPanAction, ETriggerEvent::Canceled, this, &AAscPlayerCharacterController::OnCameraPanFinished);

	EnhancedInputComponent->BindAction(CameraFocusAction, ETriggerEvent::Started,this, &AAscPlayerCharacterController::OnCameraFocusStarted);
	
	EnhancedInputComponent->BindAction(CameraZoomAction, ETriggerEvent::Triggered, this, &AAscPlayerCharacterController::OnCameraZoomTriggered);
	
	EnhancedInputComponent->BindAction(CameraRotateHoldAction, ETriggerEvent::Started, this, &AAscPlayerCharacterController::OnCameraRotateStarted);

	EnhancedInputComponent->BindAction(CameraRotateHoldAction, ETriggerEvent::Completed, this, &AAscPlayerCharacterController::OnCameraRotateFinished);

	EnhancedInputComponent->BindAction(CameraRotateHoldAction, ETriggerEvent::Canceled, this, &AAscPlayerCharacterController::OnCameraRotateFinished);

	EnhancedInputComponent->BindAction(CameraRotateAction, ETriggerEvent::Triggered, this, &AAscPlayerCharacterController::OnCameraRotateTriggered);
}

void AAscPlayerCharacterController::OnGameplayClickStarted()
{
	APawn* ControlledPawn = GetPawn();
	if (!IsLocalController() || !ControlledPawn || IsMoveInputIgnored() || bIsRotatingCamera || IsDialogueActive())
	{
		return;
	}

	CancelTrackedMove();
	Observation = FText::GetEmpty();

	FHitResult Hit;
	if (!GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility), false, Hit) || !Hit.bBlockingHit)
	{
		return;
	}
	if (const auto* Participant = Cast<IAscDialogueParticipant>(Hit.GetActor());
		Participant && (Participant->GetAvailableDialogue() || !Cast<AAscBaseCharacter>(Hit.GetActor())))
	{
		RequestDialogue(Hit.GetActor());
		return;
	}
	if (AAscClue* Clue = Cast<AAscClue>(Hit.GetActor()))
	{
		RequestInspection(*Clue);
		return;
	}
	if (AAscSecretPassage* Passage = Cast<AAscSecretPassage>(Hit.GetActor()))
	{
		if (IsPassageAvailable(*Passage))
		{
			RequestPassageInteraction(*Passage);
			return;
		}
	}
	if (AAscEnemy* Enemy = Cast<AAscEnemy>(Hit.GetActor()))
	{
		RequestBasicAttack(*Enemy);
		return;
	}

	UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation Destination;
	if (!Navigation || !Navigation->ProjectPointToNavigation(Hit.ImpactPoint, Destination, NavigationProjectionExtent, &GetNavAgentPropertiesRef()))
	{
		return;
	}

	const AAscPlayerCharacter* ControlledCharacter = Cast<AAscPlayerCharacter>(ControlledPawn);
	if (ControlledCharacter && ControlledCharacter->GetCombatEncounter())
	{
		const FVector Start = GetNavAgentLocation();
		const ANavigationData* NavData = Navigation->GetNavDataForProps(GetNavAgentPropertiesRef(), Start);
		if (NavData)
		{
			FPathFindingQuery Query(this, *NavData, Start, Destination.Location);
			Query.SetAllowPartialPaths(false);
			FAIMoveRequest Move(Destination.Location);
			Move.SetAcceptanceRadius(5.f);
			Move.SetReachTestIncludesAgentRadius(false);
			StartTrackedMove(Move, Navigation->FindPathSync(Query), nullptr);
		}
		return;
	}
	UAIBlueprintHelperLibrary::SimpleMoveToLocation(this, Destination.Location);
}

void AAscPlayerCharacterController::RequestBasicAttack(AAscEnemy& Enemy)
{
	AAscPlayerCharacter* Attacker = Cast<AAscPlayerCharacter>(GetPawn());
	const UAscBasicAttackAbility* Ability = Attacker ? Attacker->GetBasicAttackAbilityDefaults() : nullptr;
	if (!Ability)
	{
		return;
	}

	const AAscCombatEncounter* Encounter = Attacker->GetCombatEncounter();
	if ((Encounter && !Encounter->CanAttack(*Attacker, Enemy, Ability->GetActionPointCost())) ||
		(!Encounter && Enemy.GetCombatEncounter()))
	{
		return;
	}

	StopMovement();
	if (Ability->IsTargetInRange(*Attacker, Enemy))
	{
		Attacker->SendBasicAttackEvent(Enemy);
		return;
	}

	TryApproachCombatTarget(*Attacker, Enemy, Ability->GetAttackRange(), NavigationProjectionExtent,
		[this, &Enemy](const FAIMoveRequest& Move, const FPathFindingResult& Path)
		{
			return StartTrackedMove(Move, Path, &Enemy);
		});
}

bool AAscPlayerCharacterController::StartTrackedMove(const FAIMoveRequest& Move, const FPathFindingResult& Path, AAscEnemy* AttackTarget)
{
	AAscPlayerCharacter* ControlledCharacter = Cast<AAscPlayerCharacter>(GetPawn());
	if (!ControlledCharacter || !Path.IsSuccessful() || !Path.Path.IsValid() || !PathFollowingComponent->IsPathFollowingAllowed())
	{
		return false;
	}

	AAscCombatEncounter* Encounter = ControlledCharacter->GetCombatEncounter();
	// Attack approaches must be affordable up front. Ground moves can use the budget
	// as they go and are stopped by UpdateCombatMovement when it runs out.
	const double RequiredMovement = AttackTarget ? Path.Path->GetLength() : 0.0;
	if (Encounter && !Encounter->BeginMove(*ControlledCharacter, RequiredMovement))
	{
		return false;
	}
	TrackedMoveRequestId = PathFollowingComponent->RequestMove(Move, Path.Path);
	if (!TrackedMoveRequestId.IsValid())
	{
		if (Encounter)
		{
			Encounter->FinishMove();
		}
		return false;
	}

	PendingAttackTarget = AttackTarget;
	MovementEncounter = Encounter;
	LastCombatMoveLocation = ControlledCharacter->GetActorLocation();
	return true;
}

void AAscPlayerCharacterController::OnTrackedMoveFinished(FAIRequestID RequestId, const FPathFollowingResult& Result)
{
	if (!TrackedMoveRequestId.IsEquivalent(RequestId))
	{
		return;
	}

	AAscEnemy* Enemy = PendingAttackTarget.Get();
	AAscClue* Clue = PendingClue.Get();
	AAscSecretPassage* Passage = PendingPassage.Get();
	AActor* NPC = PendingDialogueNPC.Get();
	PendingDialogueNPC.Reset();
	PendingClue.Reset();
	PendingPassage.Reset();
	PendingAttackTarget.Reset();
	TrackedMoveRequestId = FAIRequestID::InvalidRequest;
	UpdateCombatMovement();
	ReleaseCombatMovement();

	if (Result.IsSuccess() && NPC)
	{
		BeginDialogueIfInReach(*NPC);
	}

	if (Result.IsSuccess() && Clue)
	{
		InspectIfInReach(*Clue);
	}
	if (Result.IsSuccess() && Passage)
	{
		OpenPassageIfInReach(*Passage);
	}

	AAscPlayerCharacter* Attacker = Cast<AAscPlayerCharacter>(GetPawn());
	const UAscBasicAttackAbility* Ability = Attacker ? Attacker->GetBasicAttackAbilityDefaults() : nullptr;
	if (Result.IsSuccess() && Ability && IsValid(Enemy) && Ability->IsTargetInRange(*Attacker, *Enemy))
	{
		Attacker->SendBasicAttackEvent(*Enemy);
	}
}

void AAscPlayerCharacterController::CancelTrackedMove()
{
	const FAIRequestID CanceledRequest = TrackedMoveRequestId;
	PendingDialogueNPC.Reset();
	PendingClue.Reset();
	PendingPassage.Reset();
	PendingAttackTarget.Reset();
	TrackedMoveRequestId = FAIRequestID::InvalidRequest;
	UpdateCombatMovement();
	ReleaseCombatMovement();

	if (CanceledRequest.IsValid())
	{
		PathFollowingComponent->AbortMove(*this, FPathFollowingResultFlags::ForcedScript, CanceledRequest);
	}
}

bool AAscPlayerCharacterController::UpdateCombatMovement()
{
	AAscCombatEncounter* Encounter = MovementEncounter.Get();
	const APawn* ControlledPawn = GetPawn();
	if (!Encounter || !ControlledPawn)
	{
		return false;
	}
	const FVector Location = ControlledPawn->GetActorLocation();
	const double Distance = FVector::Distance(LastCombatMoveLocation, Location);
	LastCombatMoveLocation = Location;
	return Encounter->ConsumeMovement(Distance);
}

void AAscPlayerCharacterController::ReleaseCombatMovement()
{
	if (AAscCombatEncounter* Encounter = MovementEncounter.Get())
	{
		MovementEncounter.Reset();
		Encounter->FinishMove();
	}
}

void AAscPlayerCharacterController::EndCombatTurn()
{
	if (IsDialogueActive())
	{
		return;
	}
	const AAscPlayerCharacter* ControlledCharacter = Cast<AAscPlayerCharacter>(GetPawn());
	if (AAscCombatEncounter* Encounter = ControlledCharacter ? ControlledCharacter->GetCombatEncounter() : nullptr)
	{
		CancelTrackedMove();
		Encounter->EndTurn();
	}
}

void AAscPlayerCharacterController::RequestInspection(AAscClue& Clue)
{
	const AAscPlayerCharacter* PlayerCharacter = Cast<AAscPlayerCharacter>(GetPawn());
	if (!PlayerCharacter || PlayerCharacter->IsDead() || PlayerCharacter->GetCombatEncounter() || Clue.ClueId.IsNone())
	{
		return;
	}
	StopMovement();
	const FVector Start = PlayerCharacter->GetNavAgentLocation();
	if (Clue.CanInspectFrom(Start))
	{
		InspectIfInReach(Clue);
		return;
	}
	UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const ANavigationData* NavData = Navigation ? Navigation->GetNavDataForProps(PlayerCharacter->GetNavAgentPropertiesRef(), Start) : nullptr;
	if (!NavData)
	{
		return;
	}
	const FVector Center = Clue.GetActorLocation();
	FVector NearSide = (Start - Center).GetSafeNormal2D();
	if (NearSide.IsNearlyZero())
	{
		NearSide = FVector::ForwardVector;
	}
	for (float Angle : {0.f, 45.f, -45.f, 90.f, -90.f, 135.f, -135.f, 180.f})
	{
		const FVector Point = Center + NearSide.RotateAngleAxis(Angle, FVector::UpVector) * Clue.InspectionDistance * 0.75f;
		FNavLocation Goal;
		if (!Navigation->ProjectPointToNavigation(Point, Goal, NavigationProjectionExtent, NavData) ||
			!Clue.CanInspectFrom(Goal.Location))
		{
			continue;
		}
		FPathFindingQuery Query(PlayerCharacter, *NavData, Start, Goal.Location);
		Query.SetAllowPartialPaths(false);
		FAIMoveRequest Move(Goal.Location);
		Move.SetAcceptanceRadius(3.f);
		Move.SetReachTestIncludesAgentRadius(false);
		if (StartTrackedMove(Move, Navigation->FindPathSync(Query), nullptr))
		{
			PendingClue = &Clue;
			return;
		}
	}
}

void AAscPlayerCharacterController::InspectIfInReach(AAscClue& Clue)
{
	const AAscPlayerCharacter* PlayerCharacter = Cast<AAscPlayerCharacter>(GetPawn());
	if (PlayerCharacter && !PlayerCharacter->IsDead() && !PlayerCharacter->GetCombatEncounter() && Clue.CanInspectFrom(PlayerCharacter->GetNavAgentLocation()))
	{
		DiscoveredClues.Add(Clue.ClueId);
		Observation = Clue.Observation;
		if (StatusMessage.IsEmpty())
		{
			SetClueText(Observation);
		}
	}
}

bool AAscPlayerCharacterController::IsPassageAvailable(const AAscSecretPassage& Passage) const
{
	return !Passage.IsOpened() && (Passage.RequiredClueId.IsNone() || HasDiscoveredClue(Passage.RequiredClueId));
}

void AAscPlayerCharacterController::RequestPassageInteraction(AAscSecretPassage& Passage)
{
	const AAscPlayerCharacter* PlayerCharacter = Cast<AAscPlayerCharacter>(GetPawn());
	if (!PlayerCharacter || PlayerCharacter->IsDead() || PlayerCharacter->GetCombatEncounter() || !IsPassageAvailable(Passage))
	{
		return;
	}
	StopMovement();
	const FVector Start = PlayerCharacter->GetNavAgentLocation();
	if (Passage.CanInteractFrom(Start))
	{
		OpenPassageIfInReach(Passage);
		return;
	}
	UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const ANavigationData* NavData = Navigation ? Navigation->GetNavDataForProps(PlayerCharacter->GetNavAgentPropertiesRef(), Start) : nullptr;
	if (!NavData)
	{
		return;
	}
	const FVector Center = Passage.GetInteractionLocation();
	FVector NearSide = (Start - Center).GetSafeNormal2D();
	if (NearSide.IsNearlyZero())
	{
		NearSide = FVector::ForwardVector;
	}
	for (float RadiusScale : {0.75f, 0.9f})
	{
		for (float Angle : {0.f, 45.f, -45.f, 90.f, -90.f, 135.f, -135.f, 180.f})
		{
			const FVector Point = Center + NearSide.RotateAngleAxis(Angle, FVector::UpVector) * Passage.InteractionDistance * RadiusScale;
			FNavLocation Goal;
			if (!Navigation->ProjectPointToNavigation(Point, Goal, NavigationProjectionExtent, NavData) ||
				!Passage.CanInteractFrom(Goal.Location))
			{
				continue;
			}
			FPathFindingQuery Query(PlayerCharacter, *NavData, Start, Goal.Location);
			Query.SetAllowPartialPaths(false);
			FAIMoveRequest Move(Goal.Location);
			Move.SetAcceptanceRadius(3.f);
			Move.SetReachTestIncludesAgentRadius(false);
			if (StartTrackedMove(Move, Navigation->FindPathSync(Query), nullptr))
			{
				PendingPassage = &Passage;
				return;
			}
		}
	}
}

void AAscPlayerCharacterController::OpenPassageIfInReach(AAscSecretPassage& Passage)
{
	const AAscPlayerCharacter* PlayerCharacter = Cast<AAscPlayerCharacter>(GetPawn());
	if (PlayerCharacter && !PlayerCharacter->IsDead() && !PlayerCharacter->GetCombatEncounter() &&
		IsPassageAvailable(Passage) && Passage.CanInteractFrom(PlayerCharacter->GetNavAgentLocation()))
	{
		Passage.Open();
		Observation = Passage.OpenObservation;
		if (StatusMessage.IsEmpty())
		{
			SetClueText(Observation);
		}
	}
}

void AAscPlayerCharacterController::ShowStatusMessage(const FText& Text, float DurationSeconds)
{
	StatusMessage = Text;
	GetWorldTimerManager().ClearTimer(StatusMessageTimer);
	if (!StatusMessage.IsEmpty() && DurationSeconds > 0.f)
	{
		GetWorldTimerManager().SetTimer(StatusMessageTimer, this, &AAscPlayerCharacterController::ClearStatusMessage, DurationSeconds, false);
	}
	if (!StatusMessage.IsEmpty())
	{
		SetClueText(StatusMessage, true);
	}
}

void AAscPlayerCharacterController::ClearStatusMessage()
{
	StatusMessage = FText::GetEmpty();
	SetClueText(FText::GetEmpty(), false);
}

void AAscPlayerCharacterController::SetClueText(const FText& Text, bool bTopOfScreen)
{
	if (CurrentClueText.EqualTo(Text) && bClueMessageAtTop == bTopOfScreen)
	{
		return;
	}
	CurrentClueText = Text;
	if (!ClueMessage)
	{
		ClueMessage = CreateWidget<UAscClueMessage>(this);
		ClueMessage->AddToViewport(50);
		bClueMessageAtTop = !bTopOfScreen;
	}
	if (bClueMessageAtTop != bTopOfScreen)
	{
		bClueMessageAtTop = bTopOfScreen;
		if (bTopOfScreen)
		{
			ClueMessage->SetAnchorsInViewport(FAnchors(0.5f, 0.08f));
			ClueMessage->SetAlignmentInViewport(FVector2D(0.5f, 0.f));
		}
		else
		{
			ClueMessage->SetAnchorsInViewport(FAnchors(0.5f, 0.88f));
			ClueMessage->SetAlignmentInViewport(FVector2D(0.5f, 1.f));
		}
	}
	ClueMessage->ShowText(Text);
}

void AAscPlayerCharacterController::CursorTrace()
{
	if (IsDialogueActive())
	{
		return;
	}
	FHitResult Hit;
	GetHitResultUnderCursor(ECC_Visibility, false, Hit);
	AActor* Hover = Hit.GetActor();
	AAscClue* Clue = Cast<AAscClue>(Hover);
	const auto* Participant = Cast<IAscDialogueParticipant>(Hover);
	AAscSecretPassage* Passage = Cast<AAscSecretPassage>(Hover);
	const AAscPlayerCharacter* PlayerCharacter = Cast<AAscPlayerCharacter>(GetPawn());
	const bool bCanExplore = PlayerCharacter && !PlayerCharacter->IsDead() && !PlayerCharacter->GetCombatEncounter();
	if (!bCanExplore)
	{
		if (Participant && !Cast<AAscBaseCharacter>(Hover))
		{
			Hover = nullptr;
		}
		Participant = nullptr;
		Observation = FText::GetEmpty();
		if (Clue)
		{
			Clue = nullptr;
			Hover = nullptr;
		}
		if (Passage)
		{
			Passage = nullptr;
			Hover = nullptr;
		}
	}
	else if (Passage && !IsPassageAvailable(*Passage))
	{
		Passage = nullptr;
		Hover = nullptr;
	}
	if (HoveredActor.Get() != Hover)
	{
		if (ISelectableInterface* Old = Cast<ISelectableInterface>(HoveredActor.Get()))
		{
			Old->UnHighlightActor();
		}
		HoveredActor = Hover;
		if (ISelectableInterface* New = Cast<ISelectableInterface>(Hover))
		{
			New->HighlightActor();
		}
	}
	const bool bShowingStatus = !StatusMessage.IsEmpty();
	FText DisplayedText = StatusMessage;
	if (!bShowingStatus)
	{
		if (!Observation.IsEmpty())
		{
			DisplayedText = Observation;
		}
		else if (Clue)
		{
			DisplayedText = Clue->Prompt;
		}
		else if (Participant && Participant->GetAvailableDialogue())
		{
			DisplayedText = Participant->GetDialoguePrompt();
		}
		else if (Passage)
		{
			DisplayedText = Passage->Prompt;
		}
	}
	SetClueText(DisplayedText, bShowingStatus);
}

void AAscPlayerCharacterController::OnCameraZoomTriggered(const FInputActionValue& Value)
{
	if (IsDialogueActive())
	{
		return;
	}
	if (IsValid(CameraRig))
	{
		CameraRig->AddZoomInput(Value.Get<float>());
	}
}

void AAscPlayerCharacterController::CreateCameraRig()
{
	if (!IsLocalController() || IsValid(CameraRig))
	{
		return;
	}

	if (!CameraRigClass)
	{
		UE_LOG(LogAscendenciaInput, Error, TEXT("Assign CameraRigClass in the controller Blueprint."));
		return;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const FVector InitialLocation = GetPawn() ? GetPawn()->GetActorLocation() : FVector::ZeroVector;

	CameraRig = GetWorld()->SpawnActor<AAscCRPGCameraRig>(CameraRigClass, InitialLocation, FRotator::ZeroRotator, SpawnParameters);

	if (!IsValid(CameraRig))
	{
		UE_LOG(LogAscendenciaInput, Error, TEXT("Failed to spawn the camera rig."));
		return;
	}

	CameraRig->FocusOnPlayer();

	SetViewTarget(CameraRig);
}

void AAscPlayerCharacterController::UpdateCameraManager(
	float DeltaSeconds)
{
	if (IsLocalController() && IsValid(CameraRig))
	{
		CameraRig->UpdateCamera(
			DeltaSeconds,
			GetPawn());
	}

	Super::UpdateCameraManager(DeltaSeconds);
}

void AAscPlayerCharacterController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	UpdateDialogueState();
	if (MovementEncounter.IsValid() && !UpdateCombatMovement())
	{
		CancelTrackedMove();
	}
	
	CursorTrace();
}

void AAscPlayerCharacterController::EndPlay(
	const EEndPlayReason::Type EndPlayReason)
{
	EndDialogue();
	GetWorldTimerManager().ClearTimer(StatusMessageTimer);
	CancelTrackedMove();
	PathFollowingComponent->OnRequestFinished.RemoveAll(this);
	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		InputSubsystem->RemoveMappingContext(CombatMappingContext);
	}
	if (IsValid(CameraRig))
	{
		CameraRig->Destroy();
		CameraRig = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

void AAscPlayerCharacterController::OnUnPossess()
{
	EndDialogue();
	CancelTrackedMove();
	Super::OnUnPossess();
}

void AAscPlayerCharacterController::OnCameraPanTriggered(
	const FInputActionValue& Value)
{
	if (IsDialogueActive())
	{
		return;
	}
	if (IsValid(CameraRig))
	{
		CameraRig->SetPanInput(Value.Get<FVector2D>());
	}
}

void AAscPlayerCharacterController::OnCameraPanFinished()
{
	if (IsValid(CameraRig))
	{
		CameraRig->SetPanInput(FVector2D::ZeroVector);
	}
}

void AAscPlayerCharacterController::OnCameraFocusStarted()
{
	if (IsDialogueActive())
	{
		return;
	}
	if (IsValid(CameraRig))
	{
		CameraRig->FocusOnPlayer();
	}
}

void AAscPlayerCharacterController::OnCameraRotateStarted()
{
	if (IsDialogueActive())
	{
		return;
	}
	if (!IsLocalController() || !IsValid(CameraRig) || bIsRotatingCamera)
	{
		return;
	}

	float MouseX = 0.0f;
	float MouseY = 0.0f;

	bHasSavedCursorPosition = GetMousePosition(MouseX, MouseY);

	if (bHasSavedCursorPosition)
	{
		SavedCursorPosition = FVector2D(MouseX, MouseY);
	}

	bIsRotatingCamera = true;
	bShowMouseCursor = false;

	FInputModeGameOnly InputMode;
	InputMode.SetConsumeCaptureMouseDown(false);
	SetInputMode(InputMode);
}

void AAscPlayerCharacterController::OnCameraRotateTriggered(
	const FInputActionValue& Value)
{
	if (!bIsRotatingCamera || !IsValid(CameraRig))
	{
		return;
	}

	CameraRig->AddRotationInput(Value.Get<float>());
}

void AAscPlayerCharacterController::OnCameraRotateFinished()
{
	if (!bIsRotatingCamera)
	{
		return;
	}

	bIsRotatingCamera = false;
	bShowMouseCursor = true;

	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);

	if (bHasSavedCursorPosition)
	{
		SetMouseLocation(FMath::RoundToInt(SavedCursorPosition.X), FMath::RoundToInt(SavedCursorPosition.Y));
	}

	bHasSavedCursorPosition = false;
}

