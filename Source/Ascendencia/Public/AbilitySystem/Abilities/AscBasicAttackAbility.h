#pragma once

#include "Abilities/GameplayAbility.h"
#include "AscBasicAttackAbility.generated.h"

class UGameplayEffect;

UCLASS(Abstract, Blueprintable)
class ASCENDENCIA_API UAscBasicAttackAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UAscBasicAttackAbility();
	float GetAttackRange() const { return AttackRange; }
	int32 GetActionPointCost() const { return ActionPointCost; }
	bool IsTargetInRange(const AActor& Attacker, const AActor& Target) const;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0", Units = "cm"))
	float AttackRange = 200.f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0"))
	int32 ActionPointCost = 2;

	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

private:
	FGameplayAbilityTargetDataHandle GetTargetInRange(const FGameplayAbilityActorInfo& ActorInfo,
		const FGameplayEventData* TriggerEventData) const;
};
