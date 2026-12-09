#include "Combat/CombatApproach.h"

#include "AITypes.h"
#include "Character/AscBaseCharacter.h"
#include "NavigationSystem.h"

bool TryApproachCombatTarget(AAscBaseCharacter& Attacker, const AAscBaseCharacter& Target, float Range,
	const FVector& NavigationProjectionExtent, TFunctionRef<bool(const FAIMoveRequest&, const FPathFindingResult&)> StartMove)
{
	UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Attacker.GetWorld());
	const FVector Start = Attacker.GetNavAgentLocation();
	const ANavigationData* NavData = Navigation ? Navigation->GetNavDataForProps(Attacker.GetNavAgentPropertiesRef(), Start) : nullptr;
	if (!NavData || Range <= 0.f)
	{
		return false;
	}

	const FVector EnemyLocation = Target.GetActorLocation();
	const FVector EnemyFeet = Target.GetNavAgentLocation();
	const FVector FeetToCenter = Attacker.GetActorLocation() - Start;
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

		FPathFindingQuery Query(&Attacker, *NavData, Start, Destination.Location);
		Query.SetAllowPartialPaths(false);
		const FPathFindingResult Path = Navigation->FindPathSync(Query);
		FAIMoveRequest Move(Destination.Location);
		Move.SetAcceptanceRadius(AcceptanceRadius);
		Move.SetReachTestIncludesAgentRadius(false);
		if (Path.IsSuccessful() && Path.Path.IsValid() && StartMove(Move, Path))
		{
			return true;
		}
	}
	return false;
}
