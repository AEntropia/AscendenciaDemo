#pragma once

#include "CoreMinimal.h"

class AAscBaseCharacter;
struct FAIMoveRequest;
struct FPathFindingResult;

bool TryApproachCombatTarget(AAscBaseCharacter& Attacker, const AAscBaseCharacter& Target, float Range,
	const FVector& NavigationProjectionExtent, TFunctionRef<bool(const FAIMoveRequest&, const FPathFindingResult&)> StartMove);
