#include "Character/AscNPC.h"
#include "Ascendencia/Ascendencia.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"

AAscNPC::AAscNPC()
{
	Prompt = NSLOCTEXT("AscDialogue", "Talk", "Conversar");
	ClickArea = CreateDefaultSubobject<UBoxComponent>(TEXT("ClickArea"));
	SetRootComponent(ClickArea);
	ClickArea->SetBoxExtent(FVector(35.f, 35.f, 90.f));
	ClickArea->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ClickArea->SetCollisionResponseToAllChannels(ECR_Ignore);
	ClickArea->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	ClickArea->SetGenerateOverlapEvents(false);
	ClickArea->SetCanEverAffectNavigation(false);

	NPCSkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("NPCSkeletalMesh"));
	NPCSkeletalMesh->SetupAttachment(ClickArea);
	NPCSkeletalMesh->SetRelativeLocation(FVector(0.f, 0.f, -90.f));
	NPCSkeletalMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	NPCSkeletalMesh->SetGenerateOverlapEvents(false);
	NPCSkeletalMesh->SetCanEverAffectNavigation(false);
	NPCSkeletalMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_BLUE);
}

FVector AAscNPC::GetInteractionLocation() const
{
	return GetActorLocation() - FVector(0.f, 0.f, ClickArea->GetScaledBoxExtent().Z);
}

void AAscNPC::HighlightActor()
{
	NPCSkeletalMesh->SetRenderCustomDepth(true);
}

void AAscNPC::UnHighlightActor()
{
	NPCSkeletalMesh->SetRenderCustomDepth(false);
}
