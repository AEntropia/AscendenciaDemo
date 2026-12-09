#include "AbilitySystem/Abilities/AscBasicAttackAbility.h"

#include "AbilitySystem/AscGameplayTags.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Character/AscEnemy.h"
#include "Combat/AscCombatEncounter.h"
#include "Combat/AscAttackProjectile.h"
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

	const AAscBaseCharacter* Combatant = Cast<AAscBaseCharacter>(Target);
	const AAscBaseCharacter* Attacker = Cast<AAscBaseCharacter>(ActorInfo.AvatarActor.Get());
	if (!Attacker || Attacker->IsDead() || !IsValid(Combatant) || Combatant->IsDead() || Attacker == Combatant ||
		(!Attacker->GetCombatEncounter() && !Combatant->IsA<AAscEnemy>()) || !IsTargetInRange(*Attacker, *Combatant))
	{
		return {};
	}

	if (TriggerEventData)
	{
		// The event gives a read-only reference, while GAS target data needs a mutable actor to apply effects.
		return UAbilitySystemBlueprintLibrary::AbilityTargetDataFromActor(const_cast<AAscBaseCharacter*>(Combatant));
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
	AAscBaseCharacter* Attacker = Cast<AAscBaseCharacter>(ActorInfo->AvatarActor.Get());
	const AAscBaseCharacter* Target = Targets.IsEmpty() ? nullptr : Cast<AAscBaseCharacter>(Targets[0].Get());
	AAscCombatEncounter* Encounter = Attacker ? Attacker->GetCombatEncounter() : nullptr;
	if (ProjectileClass && Attacker && Target)
	{
		USkeletalMeshComponent* Mesh = Attacker->GetMesh();
		FCollisionQueryParams Query(SCENE_QUERY_STAT(AscRangedAttack), false, Attacker);
		Query.AddIgnoredActor(Target);
		if (!Attacker->GetBasicAttackMontage() || !Mesh->DoesSocketExist(ReleaseSocket) ||
			Attacker->GetWorld()->SweepTestByChannel(Mesh->GetSocketLocation(ReleaseSocket), Target->GetActorLocation(),
				FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(5.f), Query))
		{
			EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
			return;
		}
	}
	if (!Target || (!Encounter && Target->GetCombatEncounter()) ||
		(Encounter && !Encounter->BeginAttack(*Attacker, *Target, ActionPointCost)))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	AttackEncounter = Encounter;
	UAnimMontage* Montage = Attacker->GetBasicAttackMontage();
	UAnimInstance* Animation = ActorInfo->GetAnimInstance();
	if ((Montage && !Animation) || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	bAttackCommitted = true;
	PendingDamage = DamageSpec;
	PendingTarget = TargetData;
	if (!Montage)
	{
		AnimNotify_Impact();
		MontageCompleted();
		return;
	}

	const FVector Direction = (Target->GetActorLocation() - Attacker->GetActorLocation()).GetSafeNormal2D();
	if (!Direction.IsNearlyZero())
	{
		Attacker->SetActorRotation(Direction.Rotation());
	}
	AttackAnimation = Animation;
	Animation->AddExternalNotifyHandler(this, GetAttackNotifyName());
	UAbilityTask_PlayMontageAndWait* Task = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this, NAME_None, Montage, 1.f, NAME_None, true, 0.f, 0.f, true);
	Task->OnCompleted.AddDynamic(this, &UAscBasicAttackAbility::MontageCompleted);
	Task->OnInterrupted.AddDynamic(this, &UAscBasicAttackAbility::MontageInterrupted);
	Task->OnCancelled.AddDynamic(this, &UAscBasicAttackAbility::MontageInterrupted);
	Task->ReadyForActivation();
}

void UAscBasicAttackAbility::AnimNotify_Impact()
{
	if (!IsActive() || !PendingDamage.IsValid() || PendingTarget.Num() == 0)
	{
		return;
	}
	const TArray<TWeakObjectPtr<AActor>> Targets = PendingTarget.Get(0)->GetActors();
	const AAscBaseCharacter* Target = Targets.IsEmpty() ? nullptr : Cast<AAscBaseCharacter>(Targets[0].Get());
	const AAscBaseCharacter* Attacker = Cast<AAscBaseCharacter>(GetAvatarActorFromActorInfo());
	if (IsValid(Attacker) && !Attacker->IsDead() && IsValid(Target) && !Target->IsDead() && IsTargetInRange(*Attacker, *Target))
	{
		ApplyPendingDamage();
	}
}

FName UAscBasicAttackAbility::GetAttackNotifyName() const
{
	return ProjectileClass ? GET_FUNCTION_NAME_CHECKED(UAscBasicAttackAbility, AnimNotify_Release) :
		GET_FUNCTION_NAME_CHECKED(UAscBasicAttackAbility, AnimNotify_Impact);
}

void UAscBasicAttackAbility::AnimNotify_Release()
{
	if (bReleased || bMontageFinished || !IsActive() || PendingTarget.Num() == 0)
	{
		return;
	}
	bReleased = true;
	const auto Targets = PendingTarget.Get(0)->GetActors();
	AAscBaseCharacter* Target = Targets.IsEmpty() ? nullptr : Cast<AAscBaseCharacter>(Targets[0].Get());
	AAscBaseCharacter* Attacker = Cast<AAscBaseCharacter>(GetAvatarActorFromActorInfo());
	if (!IsValid(Target) || Target->IsDead() || !IsValid(Attacker) || Attacker->IsDead())
	{
		return;
	}
	const FVector Start = Attacker->GetMesh()->GetSocketLocation(ReleaseSocket);
	const FVector Direction = (Target->GetActorLocation() - Start).GetSafeNormal();
	FActorSpawnParameters Params;
	Params.Owner = Attacker;
	Params.Instigator = Attacker;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AAscAttackProjectile* Shot = Attacker->GetWorld()->SpawnActor<AAscAttackProjectile>(
		ProjectileClass, Start, Direction.Rotation(), Params);
	if (Shot)
	{
		InFlight = Shot;
		Shot->OnProjectileHit.BindUObject(this, &UAscBasicAttackAbility::ProjectileHit);
		Shot->OnDestroyed.AddDynamic(this, &UAscBasicAttackAbility::ProjectileDestroyed);
		Shot->Launch(Direction, ProjectileTrail, ProjectileImpact);
	}
}

void UAscBasicAttackAbility::ProjectileHit(AActor* HitActor)
{
	if (!IsActive() || PendingTarget.Num() == 0 || !PendingDamage.IsValid())
	{
		return;
	}
	const auto Targets = PendingTarget.Get(0)->GetActors();
	const AAscBaseCharacter* Hit = Cast<AAscBaseCharacter>(HitActor);
	if (IsValid(Hit) && !Hit->IsDead() && !Targets.IsEmpty() && Targets[0].Get() == Hit)
	{
		ApplyPendingDamage();
	}
}

void UAscBasicAttackAbility::ApplyPendingDamage()
{
	const FGameplayEffectSpecHandle Damage = PendingDamage;
	PendingDamage.Clear();
	ApplyGameplayEffectSpecToTarget(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, Damage, PendingTarget);
}

void UAscBasicAttackAbility::ProjectileDestroyed(AActor* Projectile)
{
	InFlight.Reset();
	if (bMontageFinished)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, bMontageInterrupted);
	}
}

void UAscBasicAttackAbility::MontageCompleted()
{
	bMontageFinished = true;
	if (!InFlight.IsValid())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, bMontageInterrupted);
	}
}

void UAscBasicAttackAbility::MontageInterrupted()
{
	bMontageInterrupted = true;
	MontageCompleted();
}

void UAscBasicAttackAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (!IsEndAbilityValid(Handle, ActorInfo))
	{
		return;
	}
	if (UAnimInstance* Animation = AttackAnimation.Get())
	{
		Animation->RemoveExternalNotifyHandler(this, GetAttackNotifyName());
	}
	if (AAscAttackProjectile* Shot = InFlight.Get())
	{
		Shot->OnProjectileHit.Unbind();
		Shot->OnDestroyed.RemoveDynamic(this, &UAscBasicAttackAbility::ProjectileDestroyed);
	}
	InFlight.Reset();
	bReleased = false;
	bMontageFinished = false;
	bMontageInterrupted = false;
	AAscCombatEncounter* Encounter = AttackEncounter.Get();
	const bool bCommitted = bAttackCommitted;
	AttackEncounter.Reset();
	AttackAnimation.Reset();
	PendingTarget.Clear();
	PendingDamage.Clear();
	bAttackCommitted = false;
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
	if (IsValid(Encounter))
	{
		Encounter->FinishAttack(ActionPointCost, bCommitted);
	}
}
