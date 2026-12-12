// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AITypes.h"
#include "GameFramework/PlayerController.h"
#include "AscPlayerCharacterController.generated.h"

class ISelectableInterface;
class UInputMappingContext;
class UInputAction;
class AAscCRPGCameraRig;
class AAscEnemy;
class AAscClue;
class UAscDialogueData;
class UAscDialogueWidget;
class AAscSecretPassage;
class UAscClueMessage;
class AAscCombatEncounter;
class UPathFollowingComponent;
struct FAIMoveRequest;
struct FInputActionValue;
struct FPathFollowingResult;
struct FPathFindingResult;

/**
 * 
 */
UCLASS()
class ASCENDENCIA_API AAscPlayerCharacterController : public APlayerController
{
	GENERATED_BODY()
public:
	AAscPlayerCharacterController();
	virtual void UpdateCameraManager(float DeltaSeconds) override;
	
	virtual void PlayerTick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void EndCombatTurn();
	UFUNCTION(BlueprintPure, Category="Exploration")
	bool HasDiscoveredClue(FName Id) const { return DiscoveredClues.Contains(Id); }
	void ShowStatusMessage(const FText& Text, float DurationSeconds = 2.5f);

	UFUNCTION(BlueprintCallable, Category="Dialogue")
	void RequestDialogue(AActor* NPC);
	UFUNCTION(BlueprintCallable, Category="Dialogue")
	void EndDialogue();
	UFUNCTION(BlueprintPure, Category="Dialogue")
	bool IsDialogueActive() const { return ActiveDialogue != nullptr; }
	UFUNCTION(BlueprintCallable, Category="Dialogue")
	void ChooseDialogueOption(FName SourceNodeId, int32 ChoiceIndex);
protected:
    	virtual void BeginPlay() override;
		virtual void SetupInputComponent() override;
	virtual void EndPlay(
	const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnUnPossess() override;
    	
private:
	UPROPERTY(EditDefaultsOnly, Category="Dialogue")
	TSubclassOf<UAscDialogueWidget> DialogueWidgetClass;
	UPROPERTY(Transient)
	TObjectPtr<UAscDialogueWidget> DialogueWidget;
	UPROPERTY(Transient)
	TObjectPtr<UAscDialogueData> ActiveDialogue;
	TWeakObjectPtr<AActor> ActiveDialogueNPC;
	TWeakObjectPtr<AActor> PendingDialogueNPC;
	FName CurrentDialogueNode;
	bool CanExploreForDialogue() const;
	void BeginDialogueIfInReach(AActor& NPC);
	void UpdateDialogueState();
    	
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> GameplayMappingContext = nullptr;
	
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> ClickMoveAction = nullptr;

	UPROPERTY()
	TObjectPtr<UInputAction> EndTurnAction;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> CombatMappingContext;
	
	UPROPERTY(EditDefaultsOnly, Category = "Navigation")
	FVector NavigationProjectionExtent = FVector(50.f, 50.f, 150.f);
	
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> CameraPanAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> CameraFocusAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	TSubclassOf<AAscCRPGCameraRig> CameraRigClass;
	
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> CameraZoomAction = nullptr;
	
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> CameraRotateHoldAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> CameraRotateAction = nullptr;

	bool bIsRotatingCamera = false;

	FVector2D SavedCursorPosition = FVector2D::ZeroVector;
	bool bHasSavedCursorPosition = false;

	void OnCameraRotateStarted();
	void OnCameraRotateFinished();

	void OnCameraRotateTriggered(const FInputActionValue& Value);

	void OnCameraZoomTriggered(const FInputActionValue& Value);

	UPROPERTY(Transient)
	TObjectPtr<AAscCRPGCameraRig> CameraRig = nullptr;
	
	void CreateCameraRig();

	void OnCameraPanTriggered(const FInputActionValue& Value);
	void OnCameraPanFinished();
	void OnCameraFocusStarted();
	
	void OnGameplayClickStarted();

	UPROPERTY(VisibleAnywhere, Category = "Navigation")
	TObjectPtr<UPathFollowingComponent> PathFollowingComponent;

	TWeakObjectPtr<AAscEnemy> PendingAttackTarget;
	FAIRequestID TrackedMoveRequestId;
	TWeakObjectPtr<AAscCombatEncounter> MovementEncounter;
	FVector LastCombatMoveLocation = FVector::ZeroVector;

	void RequestBasicAttack(AAscEnemy& Enemy);
	bool StartTrackedMove(const FAIMoveRequest& Move, const FPathFindingResult& Path, AAscEnemy* AttackTarget);
	void OnTrackedMoveFinished(FAIRequestID RequestId, const FPathFollowingResult& Result);
	void CancelTrackedMove();
	bool UpdateCombatMovement();
	void ReleaseCombatMovement();

	//Highlight
	void CursorTrace();
	TWeakObjectPtr<AActor> HoveredActor;
	TWeakObjectPtr<AAscClue> PendingClue;
	TWeakObjectPtr<AAscSecretPassage> PendingPassage;
	TSet<FName> DiscoveredClues;
	UPROPERTY(Transient)
	TObjectPtr<UAscClueMessage> ClueMessage;
	FText CurrentClueText;
	bool bClueMessageAtTop = false;
	FText Observation;
	FText StatusMessage;
	FTimerHandle StatusMessageTimer;
	bool IsPassageAvailable(const AAscSecretPassage& Passage) const;
	void RequestInspection(AAscClue& Clue);
	void InspectIfInReach(AAscClue& Clue);
	void RequestPassageInteraction(AAscSecretPassage& Passage);
	void OpenPassageIfInReach(AAscSecretPassage& Passage);
	void ClearStatusMessage();
	void SetClueText(const FText& Text, bool bTopOfScreen = false);
	
};
