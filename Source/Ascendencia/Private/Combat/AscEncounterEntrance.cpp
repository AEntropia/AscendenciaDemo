#include "Combat/AscEncounterEntrance.h"

#include "Character/AscPlayerCharacter.h"
#include "Combat/AscCombatEncounter.h"

void AAscEncounterEntrance::NotifyActorBeginOverlap(AActor* OtherActor)
{
    Super::NotifyActorBeginOverlap(OtherActor);
    auto* Player = Cast<AAscPlayerCharacter>(OtherActor);
    if (!bStarted && HasAuthority() && IsValid(Encounter) && Player && Player->IsPlayerControlled())
    {
        bStarted = Encounter->StartEncounterWithMode(Player, EntryMode);
    }
}
