#pragma once

#include "Combat/AscCombatEncounter.h"
#include "Engine/TriggerBox.h"
#include "AscEncounterEntrance.generated.h"

UCLASS()
class ASCENDENCIA_API AAscEncounterEntrance : public ATriggerBox
{
    GENERATED_BODY()

public:
    virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

private:
    UPROPERTY(EditInstanceOnly, Category = "Encounter")
    TObjectPtr<AAscCombatEncounter> Encounter;

    UPROPERTY(EditInstanceOnly, Category = "Encounter")
    EAscEncounterEntryMode EntryMode = EAscEncounterEntryMode::Normal;

    bool bStarted = false;
};
