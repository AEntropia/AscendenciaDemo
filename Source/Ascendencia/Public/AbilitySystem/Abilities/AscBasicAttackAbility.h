#pragma once

#include "Abilities/GameplayAbility.h"
#include "AscBasicAttackAbility.generated.h"

class UGameplayEffect;
class AAscCombatEncounter;
class AAscAttackProjectile;
class UParticleSystem;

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

	UPROPERTY(EditDefaultsOnly, Category = "Attack|Projectile")
	TSubclassOf<AAscAttackProjectile> ProjectileClass;
	UPROPERTY(EditDefaultsOnly, Category = "Attack|Projectile")
	FName ReleaseSocket = TEXT("RightPowerSocket");
	UPROPERTY(EditDefaultsOnly, Category = "Attack|Projectile")
	TObjectPtr<UParticleSystem> ProjectileTrail;
	UPROPERTY(EditDefaultsOnly, Category = "Attack|Projectile")
	TObjectPtr<UParticleSystem> ProjectileImpact;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

private:
	UFUNCTION()
	void AnimNotify_Impact();
	UFUNCTION()
	void AnimNotify_Release();
	UFUNCTION()
	void ProjectileDestroyed(AActor* Projectile);
	void ProjectileHit(AActor* HitActor);
	void ApplyPendingDamage();
	FName GetAttackNotifyName() const;
	UFUNCTION()
	void MontageCompleted();
	UFUNCTION()
	void MontageInterrupted();

	TWeakObjectPtr<AAscCombatEncounter> AttackEncounter;
	TWeakObjectPtr<UAnimInstance> AttackAnimation;
	UPROPERTY(Transient)
	FGameplayAbilityTargetDataHandle PendingTarget;
	UPROPERTY(Transient)
	FGameplayEffectSpecHandle PendingDamage;
	bool bAttackCommitted = false;
	bool bReleased = false;
	bool bMontageFinished = false;
	bool bMontageInterrupted = false;
	TWeakObjectPtr<AAscAttackProjectile> InFlight;

	FGameplayAbilityTargetDataHandle GetTargetInRange(const FGameplayAbilityActorInfo& ActorInfo,
		const FGameplayEventData* TriggerEventData) const;
};
