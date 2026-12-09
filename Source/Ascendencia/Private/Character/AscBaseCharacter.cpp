#include "Character/AscBaseCharacter.h"
#include "AbilitySystem/AscAttributeSet.h"
#include "AbilitySystem/Abilities/AscBasicAttackAbility.h"
#include "AbilitySystem/AscGameplayTags.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Combat/AscCombatEncounter.h"
#include "GameFramework/CharacterMovementComponent.h"

AAscBaseCharacter::AAscBaseCharacter()
{
	PrimaryActorTick.bCanEverTick = false;
	
	LeftWeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>("LeftWeapon");
	LeftWeaponMesh->SetupAttachment(GetMesh(), FName("LeftWeaponSocket"));
	LeftWeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	
	RightWeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>("RightWeapon");
	RightWeaponMesh->SetupAttachment(GetMesh(), FName("RightWeaponSocket"));
	RightWeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

}

UAbilitySystemComponent* AAscBaseCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

AAscCombatEncounter* AAscBaseCharacter::GetCombatEncounter() const
{
	return CombatEncounter.Get();
}

void AAscBaseCharacter::SetCombatEncounter(AAscCombatEncounter* Encounter)
{
	CombatEncounter = Encounter;
}

void AAscBaseCharacter::BeginPlay()
{
	Super::BeginPlay();
	
}

void AAscBaseCharacter::InitAbilityActorInfo()
{
}

void AAscBaseCharacter::Die()
{
	if (!HasAuthority() || IsDead())
	{
		return;
	}
	LifeState = EAscLifeState::Dead;
	GetCharacterMovement()->DisableMovement();
	if (Controller)
	{
		Controller->StopMovement();
	}
	OnDeath();
	if (AAscCombatEncounter* Encounter = GetCombatEncounter())
	{
		Encounter->HandleCombatantDeath();
	}
}

void AAscBaseCharacter::OnDeath()
{
}

const UAscBasicAttackAbility* AAscBaseCharacter::GetBasicAttackAbilityDefaults() const
{
	return BasicAttackAbilityClass.GetDefaultObject();
}

void AAscBaseCharacter::GrantBasicAttack()
{
	if (HasAuthority() && BasicAttackAbilityClass && !AbilitySystemComponent->FindAbilitySpecFromClass(BasicAttackAbilityClass))
	{
		AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(BasicAttackAbilityClass, 1));
	}
}

void AAscBaseCharacter::SendBasicAttackEvent(AAscBaseCharacter& Target)
{
	FGameplayEventData EventData;
	EventData.EventTag = AscGameplayTags::Event_Combat_BasicAttack;
	EventData.Instigator = this;
	EventData.Target = &Target;
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(this, EventData.EventTag, EventData);
}

void AAscBaseCharacter::InitializeTurnAttributes()
{
	if (HasAuthority())
	{
		UAscAttributeSet* Attributes = CastChecked<UAscAttributeSet>(AttributeSet);
		Attributes->SetActionPointsPerTurn(BaseActionPointsPerTurn);
		Attributes->SetMovementPointsPerTurn(BaseMovementPointsPerTurn);
	}
}

