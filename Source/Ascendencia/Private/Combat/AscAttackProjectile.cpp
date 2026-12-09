#include "Combat/AscAttackProjectile.h"

#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"

AAscAttackProjectile::AAscAttackProjectile()
{
	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	SetRootComponent(Collision);
	Collision->InitSphereRadius(5.f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Collision->SetGenerateOverlapEvents(false);
	Collision->SetCanEverAffectNavigation(false);
	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->SetUpdatedComponent(Collision);
	Movement->InitialSpeed = 1400.f;
	Movement->ProjectileGravityScale = 0.f;
	Movement->bRotationFollowsVelocity = true;
	Movement->OnProjectileStop.AddDynamic(this, &AAscAttackProjectile::OnStopped);
	InitialLifeSpan = 3.f;
}

void AAscAttackProjectile::Launch(const FVector& Direction, UParticleSystem* Trail, UParticleSystem* Impact)
{
	Collision->IgnoreActorWhenMoving(GetInstigator(), true);
	Movement->Velocity = Direction * Movement->InitialSpeed;
	ImpactEffect = Impact;
	if (Trail)
	{
		UGameplayStatics::SpawnEmitterAttached(Trail, Collision);
	}
}

void AAscAttackProjectile::OnStopped(const FHitResult& Hit)
{
	if (ImpactEffect)
	{
		UGameplayStatics::SpawnEmitterAtLocation(this, ImpactEffect, Hit.ImpactPoint, Hit.ImpactNormal.Rotation());
	}
	OnProjectileHit.ExecuteIfBound(Hit.GetActor());
	Destroy();
}
