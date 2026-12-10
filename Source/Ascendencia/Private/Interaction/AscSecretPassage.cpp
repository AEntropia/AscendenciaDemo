#include "Interaction/AscSecretPassage.h"

#include "Ascendencia/Ascendencia.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "NavigationSystem.h"

AAscSecretPassage::AAscSecretPassage()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Prompt = NSLOCTEXT("AscSecretPassage", "PushPrompt", "Empurrar armário");
	OpenObservation = NSLOCTEXT(
		"AscSecretPassage",
		"OpenObservation",
		"Você empurra o armário seguindo as marcas no chão e revela uma passagem secreta.");

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);
	SceneRoot->SetMobility(EComponentMobility::Movable);

	PassageMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PassageMesh"));
	PassageMesh->SetupAttachment(SceneRoot);
	PassageMesh->SetMobility(EComponentMobility::Movable);
	PassageMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	PassageMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	PassageMesh->SetCanEverAffectNavigation(true);
	PassageMesh->SetRenderCustomDepth(false);
	PassageMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_YELLOW);
}

void AAscSecretPassage::HighlightActor()
{
	if (!bOpened)
	{
		PassageMesh->SetRenderCustomDepth(true);
	}
}

void AAscSecretPassage::UnHighlightActor()
{
	PassageMesh->SetRenderCustomDepth(false);
}

FVector AAscSecretPassage::GetInteractionLocation() const
{
	return PassageMesh->GetComponentLocation();
}

bool AAscSecretPassage::CanInteractFrom(const FVector& Feet) const
{
	const FVector Target = GetInteractionLocation();
	return FVector::DistSquared2D(Feet, Target) <= FMath::Square(InteractionDistance) &&
		FMath::Abs(Feet.Z - Target.Z) <= 250.f;
}

void AAscSecretPassage::Open()
{
	if (bOpened)
	{
		return;
	}

	bOpened = true;
	UnHighlightActor();
	ClosedRelativeLocation = PassageMesh->GetRelativeLocation();
	ClosedRelativeRotation = PassageMesh->GetRelativeRotation();
	MoveElapsed = 0.f;
	bMoving = true;
	SetActorTickEnabled(true);
}

void AAscSecretPassage::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bMoving)
	{
		return;
	}

	MoveElapsed += DeltaTime;
	const float Alpha = FMath::Clamp(MoveElapsed / FMath::Max(MoveDuration, 0.05f), 0.f, 1.f);
	const float Eased = FMath::InterpEaseInOut(0.f, 1.f, Alpha, 2.f);

	const FVector NewLocation = ClosedRelativeLocation + OpenOffset * Eased;
	const FRotator NewRotation = ClosedRelativeRotation + OpenRotation * Eased;
	PassageMesh->SetRelativeLocationAndRotation(NewLocation, NewRotation);

	if (Alpha >= 1.f)
	{
		bMoving = false;
		SetActorTickEnabled(false);
		FNavigationSystem::UpdateComponentData(*PassageMesh);
	}
}
