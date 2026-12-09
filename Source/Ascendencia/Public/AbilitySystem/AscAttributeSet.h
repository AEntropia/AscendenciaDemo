// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "AttributeSet.h"
#include "AscAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

USTRUCT()
struct FEffectProperties
{
	GENERATED_BODY()
	
	FEffectProperties(){}
	
	FGameplayEffectContextHandle EffectContextHandle;
	
	UPROPERTY()
	UAbilitySystemComponent* SourceASC = nullptr;
	
	UPROPERTY()
	AActor* SourceAvatarActor = nullptr;
	
	UPROPERTY()
	AController* SourceController = nullptr;
	
	UPROPERTY()
	ACharacter* SourceCharacter = nullptr;
	
	UPROPERTY()
	UAbilitySystemComponent* TargetASC = nullptr;
	
	UPROPERTY()
	AActor* TargetAvatarActor = nullptr;
	
	UPROPERTY()
	AController* TargetController = nullptr;
	
	UPROPERTY()
	ACharacter* TargetCharacter = nullptr;
};


/**
 * 
 */
UCLASS()
class ASCENDENCIA_API UAscAttributeSet : public UAttributeSet
{
	GENERATED_BODY()
	
public:
	UAscAttributeSet();
	
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue) override;
	virtual void PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data) override;
	
	UPROPERTY(BlueprintReadOnly, Category = "Vital Attribues")
	FGameplayAttributeData Health;
	ATTRIBUTE_ACCESSORS(UAscAttributeSet, Health);
	
	UPROPERTY(BlueprintReadOnly, Category = "Vital Attribues")
	FGameplayAttributeData MaxHealth;
	ATTRIBUTE_ACCESSORS(UAscAttributeSet, MaxHealth);

	// Instant damage effects add to this attribute. Each execution consumes it.
	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	FGameplayAttributeData IncomingDamage;
	ATTRIBUTE_ACCESSORS(UAscAttributeSet, IncomingDamage);

	UPROPERTY(BlueprintReadOnly, Category = "Combat|Turn")
	FGameplayAttributeData ActionPointsPerTurn;
	ATTRIBUTE_ACCESSORS(UAscAttributeSet, ActionPointsPerTurn);

	UPROPERTY(BlueprintReadOnly, Category = "Combat|Turn")
	FGameplayAttributeData MovementPointsPerTurn;
	ATTRIBUTE_ACCESSORS(UAscAttributeSet, MovementPointsPerTurn);
	
private:
	void SetEffectProperties(const struct FGameplayEffectModCallbackData& Data, FEffectProperties& Props) const;
};
