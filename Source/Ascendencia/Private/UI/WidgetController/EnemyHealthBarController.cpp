#include "UI/WidgetController/EnemyHealthBarController.h"

#include "AbilitySystem/AscAttributeSet.h"

void UEnemyHealthBarController::BindCallbacksToDependencies()
{
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAscAttributeSet::GetHealthAttribute())
		.AddUObject(this, &UEnemyHealthBarController::OnAttributeChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAscAttributeSet::GetMaxHealthAttribute())
		.AddUObject(this, &UEnemyHealthBarController::OnAttributeChanged);
}

void UEnemyHealthBarController::UnbindCallbacks()
{
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAscAttributeSet::GetHealthAttribute()).RemoveAll(this);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UAscAttributeSet::GetMaxHealthAttribute()).RemoveAll(this);
	OnHealthPercentChanged.Unbind();
}

void UEnemyHealthBarController::BroadcastInitialValues()
{
	PublishHealthPercent();
}

void UEnemyHealthBarController::OnAttributeChanged(const FOnAttributeChangeData& Change)
{
	PublishHealthPercent();
}

void UEnemyHealthBarController::PublishHealthPercent() const
{
	const UAscAttributeSet* Attributes = CastChecked<UAscAttributeSet>(AttributeSet);
	const float MaxHealth = Attributes->GetMaxHealth();
	const float Percent = MaxHealth > 0.f ? FMath::Clamp(Attributes->GetHealth() / MaxHealth, 0.f, 1.f) : 0.f;
	OnHealthPercentChanged.ExecuteIfBound(Percent);
}
