#pragma once

#include "UI/WidgetController/AscWidgetController.h"
#include "EnemyHealthBarController.generated.h"

struct FOnAttributeChangeData;

UCLASS()
class ASCENDENCIA_API UEnemyHealthBarController : public UAscWidgetController
{
	GENERATED_BODY()

public:
	DECLARE_DELEGATE_OneParam(FOnHealthPercentChanged, float);
	FOnHealthPercentChanged OnHealthPercentChanged;

	virtual void BindCallbacksToDependencies() override;
	virtual void BroadcastInitialValues() override;
	void UnbindCallbacks();

private:
	void OnAttributeChanged(const FOnAttributeChangeData& Change);
	void PublishHealthPercent() const;
};
