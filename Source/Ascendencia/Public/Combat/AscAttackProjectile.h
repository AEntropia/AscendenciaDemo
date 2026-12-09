#pragma once

#include "GameFramework/Actor.h"
#include "AscAttackProjectile.generated.h"

class UProjectileMovementComponent;
class USphereComponent;
class UParticleSystem;

UCLASS()
class ASCENDENCIA_API AAscAttackProjectile : public AActor
{
	GENERATED_BODY()

public:
	AAscAttackProjectile();
	void Launch(const FVector& Direction, UParticleSystem* Trail, UParticleSystem* Impact);
	DECLARE_DELEGATE_OneParam(FOnProjectileHit, AActor*);
	FOnProjectileHit OnProjectileHit;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USphereComponent> Collision;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UProjectileMovementComponent> Movement;
	UPROPERTY(Transient)
	TObjectPtr<UParticleSystem> ImpactEffect;

	UFUNCTION()
	void OnStopped(const FHitResult& Hit);
};
