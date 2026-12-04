// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/AscPlayerCharacterController.h"
#include "AbilitySystem/Abilities/AscBasicAttackAbility.h"
#include "AbilitySystem/AscGameplayTags.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Character/AscEnemy.h"
#include "Character/AscPlayerCharacter.h"
#include "Combat/AscCombatEncounter.h"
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
	if (!IsLocalController() || !ControlledPawn || IsMoveInputIgnored() || bIsRotatingCamera)
	{
		return;
	}

	CancelTrackedMove();

	FHitResult Hit;
	if (!GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility), false, Hit) || !Hit.bBlockingHit)
	{
		return;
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
		SendBasicAttackEvent(*Attacker, Enemy);
		return;
	}

	UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const FVector Start = Attacker->GetNavAgentLocation();
	const ANavigationData* NavData = Navigation ? Navigation->GetNavDataForProps(GetNavAgentPropertiesRef(), Start) : nullptr;
	const float Range = Ability->GetAttackRange();
	if (!NavData || Range <= 0.f || !PathFollowingComponent->IsPathFollowingAllowed())
	{
		return;
	}

	const FVector EnemyLocation = Enemy.GetActorLocation();
	const FVector EnemyFeet = Enemy.GetNavAgentLocation();
	const FVector FeetToCenter = Attacker->GetActorLocation() - Start;
	const float AcceptanceRadius = FMath::Min(15.f, Range * 0.1f);
	FVector ApproachDirection = (Start - EnemyFeet).GetSafeNormal2D();
	if (ApproachDirection.IsNearlyZero())
	{
		ApproachDirection = FVector::ForwardVector;
	}

	// Prefer the near side and try the other sides if it is blocked.
	constexpr float ApproachAngles[] = {0.f, 45.f, -45.f, 90.f, -90.f, 135.f, -135.f, 180.f};
	for (const float Angle : ApproachAngles)
	{
		const FVector Point = EnemyFeet + ApproachDirection.RotateAngleAxis(Angle, FVector::UpVector) * (Range * 0.75f);
		FNavLocation Destination;
		if (!Navigation->ProjectPointToNavigation(Point, Destination, NavigationProjectionExtent, NavData) ||
			FVector::DistSquared(Destination.Location + FeetToCenter, EnemyLocation) > FMath::Square(Range - AcceptanceRadius))
		{
			continue;
		}

		FPathFindingQuery Query(this, *NavData, Start, Destination.Location);
		Query.SetAllowPartialPaths(false);
		const FPathFindingResult Path = Navigation->FindPathSync(Query);
		FAIMoveRequest Move(Destination.Location);
		Move.SetAcceptanceRadius(AcceptanceRadius);
		Move.SetReachTestIncludesAgentRadius(false);
		if (StartTrackedMove(Move, Path, &Enemy))
		{
			return;
		}
	}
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

void AAscPlayerCharacterController::SendBasicAttackEvent(APawn& Attacker, AAscEnemy& Enemy) const
{
	FGameplayEventData EventData;
	EventData.EventTag = AscGameplayTags::Event_Combat_BasicAttack;
	EventData.Instigator = &Attacker;
	EventData.Target = &Enemy;
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(&Attacker, EventData.EventTag, EventData);
}

void AAscPlayerCharacterController::OnTrackedMoveFinished(FAIRequestID RequestId, const FPathFollowingResult& Result)
{
	if (!TrackedMoveRequestId.IsEquivalent(RequestId))
	{
		return;
	}

	AAscEnemy* Enemy = PendingAttackTarget.Get();
	PendingAttackTarget.Reset();
	TrackedMoveRequestId = FAIRequestID::InvalidRequest;
	UpdateCombatMovement();
	ReleaseCombatMovement();

	AAscPlayerCharacter* Attacker = Cast<AAscPlayerCharacter>(GetPawn());
	const UAscBasicAttackAbility* Ability = Attacker ? Attacker->GetBasicAttackAbilityDefaults() : nullptr;
	if (Result.IsSuccess() && Ability && IsValid(Enemy) && Ability->IsTargetInRange(*Attacker, *Enemy))
	{
		SendBasicAttackEvent(*Attacker, *Enemy);
	}
}

void AAscPlayerCharacterController::CancelTrackedMove()
{
	const FAIRequestID CanceledRequest = TrackedMoveRequestId;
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
	const AAscPlayerCharacter* ControlledCharacter = Cast<AAscPlayerCharacter>(GetPawn());
	if (AAscCombatEncounter* Encounter = ControlledCharacter ? ControlledCharacter->GetCombatEncounter() : nullptr)
	{
		CancelTrackedMove();
		Encounter->EndTurn();
	}
}

void AAscPlayerCharacterController::CursorTrace()
{
	FHitResult CursorHit;
	GetHitResultUnderCursor(ECC_Visibility, false, CursorHit);
	if (!CursorHit.bBlockingHit) return;
	
	LastActor = ThisActor;
	ThisActor = CursorHit.GetActor();
	
	/**
	* Line trace from cursor. There are several scenarios
	* A. LastActor is null && ThisActor is null
	*	- Do nothing
	* B. LastActor is null && ThisActor is valid
	*	- Highlight ThisActor
	* C. LastActor is Valid && ThisActor is null
	*	- UnHilight LastActor
	* D. Both actor are valid, but LastActor != ThisActor
	*	- UnHilight LastActor, and Highlight ThisActor
	* E. Both actors are valid, and are the same actor
	*	- Do nothing
	*/
	
	if (LastActor == nullptr)
	{
		if (ThisActor != nullptr)
		{
			//Case B
			ThisActor->HighlightActor();
		}
		else
		{
			//Case A
		}
	}
	else
	{
		if (ThisActor == nullptr)
		{
			//Case C
			LastActor->UnHighlightActor();
		}
		else
		{
			if (LastActor != ThisActor)
			{
				//Case D
				LastActor->UnHighlightActor();
				ThisActor->HighlightActor();
			}
			else
			{
				//Case E
			}
		}
	}
}

void AAscPlayerCharacterController::OnCameraZoomTriggered(const FInputActionValue& Value)
{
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
	if (MovementEncounter.IsValid() && !UpdateCombatMovement())
	{
		CancelTrackedMove();
	}
	
	CursorTrace();
}

void AAscPlayerCharacterController::EndPlay(
	const EEndPlayReason::Type EndPlayReason)
{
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
	CancelTrackedMove();
	Super::OnUnPossess();
}

void AAscPlayerCharacterController::OnCameraPanTriggered(
	const FInputActionValue& Value)
{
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
	if (IsValid(CameraRig))
	{
		CameraRig->FocusOnPlayer();
	}
}

void AAscPlayerCharacterController::OnCameraRotateStarted()
{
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

