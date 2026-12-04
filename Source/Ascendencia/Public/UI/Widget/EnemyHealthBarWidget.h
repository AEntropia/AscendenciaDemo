#pragma once

#include "UI/Widget/AscUserWidget.h"
#include "EnemyHealthBarWidget.generated.h"

class UProgressBar;

UCLASS(Abstract)
class ASCENDENCIA_API UEnemyHealthBarWidget : public UAscUserWidget
{
	GENERATED_BODY()

public:
	void SetHealthPercent(float Percent);

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBar;
};
