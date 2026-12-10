#include "Interaction/AscClue.h"
#include "Ascendencia/Ascendencia.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"

AAscClue::AAscClue()
{
	Prompt = NSLOCTEXT("AscClue", "Inspect", "Examinar");
	ClickArea = CreateDefaultSubobject<UBoxComponent>(TEXT("ClickArea"));
	SetRootComponent(ClickArea);
	ClickArea->SetBoxExtent(FVector(45, 25, 5));
	ClickArea->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ClickArea->SetCollisionResponseToAllChannels(ECR_Ignore);
	ClickArea->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	ClickArea->SetGenerateOverlapEvents(false);
	ClickArea->SetCanEverAffectNavigation(false);
	ClueMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ClueMesh"));
	ClueMesh->SetupAttachment(ClickArea);
	ClueMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ClueMesh->SetCanEverAffectNavigation(false);
	ClueMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_YELLOW);
}

bool AAscClue::CanInspectFrom(const FVector& Feet) const
{
	return FVector::DistSquared(Feet, GetActorLocation()) <= FMath::Square(InspectionDistance);
}

void AAscClue::HighlightActor()
{
	ClueMesh->SetRenderCustomDepth(true);
}

void AAscClue::UnHighlightActor()
{
	ClueMesh->SetRenderCustomDepth(false);
}
