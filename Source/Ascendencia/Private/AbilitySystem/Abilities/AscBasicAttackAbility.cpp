#include "AbilitySystem/Abilities/AscBasicAttackAbility.h"

#include "AbilitySystem/AscGameplayTags.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Character/AscEnemy.h"
#include "Combat/AscCombatEncounter.h"
#include "GameFramework/PlayerController.h"
#include "GameplayEffect.h"

UAscBasicAttackAbility::UAscBasicAttackAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;

	FAbilityTriggerData& AttackTrigger = AbilityTriggers.AddDefaulted_GetRef();
	AttackTrigger.TriggerTag = AscGameplayTags::Event_Combat_BasicAttack;
	AttackTrigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
}

bool UAscBasicAttackAbility::IsTargetInRange(const AActor& Attacker, const AActor& Target) const
{
	return Attacker.GetSquaredDistanceTo(&Target) <= FMath::Square(AttackRange);
}

FGameplayAbilityTargetDataHandle UAscBasicAttackAbility::GetTargetInRange(const FGameplayAbilityActorInfo& ActorInfo,
	const FGameplayEventData* TriggerEventData) const
{
	FHitResult CursorHit;
	const AActor* Target;
	if (TriggerEventData)
	{
		Target = TriggerEventData->Target.Get();
	}
	else
	{
		// Direct activation (the T shortcut) has no event payload.
		APlayerController* Controller = ActorInfo.PlayerController.Get();
		if (!Controller || !Controller->IsLocalController() ||
			!Controller->GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility), false, CursorHit))
		{
			return {};
		}
		Target = CursorHit.GetActor();
	}

	const AAscEnemy* Enemy = Cast<AAscEnemy>(Target);
	const AActor* Attacker = ActorInfo.AvatarActor.Get();
	if (!Attacker || !IsValid(Enemy) || !IsTargetInRange(*Attacker, *Enemy))
	{
		return {};
	}

	if (TriggerEventData)
	{
		// The event gives a read-only reference, while GAS target data needs a mutable actor to apply effects.
		return UAbilitySystemBlueprintLibrary::AbilityTargetDataFromActor(const_cast<AAscEnemy*>(Enemy));
	}
	return UAbilitySystemBlueprintLibrary::AbilityTargetDataFromHitResult(CursorHit);
}

void UAscBasicAttackAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	const FGameplayAbilityTargetDataHandle TargetData = GetTargetInRange(*ActorInfo, TriggerEventData);
	if (!DamageEffectClass || TargetData.Num() == 0)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const FGameplayEffectSpecHandle DamageSpec = MakeOutgoingGameplayEffectSpec(
		Handle, ActorInfo, ActivationInfo, DamageEffectClass, GetAbilityLevel(Handle, ActorInfo));
	if (!DamageSpec.IsValid())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const TArray<TWeakObjectPtr<AActor>> Targets = TargetData.Get(0)->GetActors();
	const AAscBaseCharacter* Attacker = Cast<AAscBaseCharacter>(ActorInfo->AvatarActor.Get());
	const AAscBaseCharacter* Target = Targets.IsEmpty() ? nullptr : Cast<AAscBaseCharacter>(Targets[0].Get());
	AAscCombatEncounter* Encounter = Attacker ? Attacker->GetCombatEncounter() : nullptr;
	if (!Target || (!Encounter && Target->GetCombatEncounter()) ||
		(Encounter && !Encounter->BeginAttack(*Attacker, *Target, ActionPointCost)))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const bool bCommitted = CommitAbility(Handle, ActorInfo, ActivationInfo);
	if (bCommitted)
	{
		ApplyGameplayEffectSpecToTarget(Handle, ActorInfo, ActivationInfo, DamageSpec, TargetData);
	}
	if (IsValid(Encounter))
	{
		Encounter->FinishAttack(ActionPointCost, bCommitted);
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, !bCommitted);
}
