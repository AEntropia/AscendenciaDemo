#include "UI/Widget/EnemyHealthBarWidget.h"

#include "Components/ProgressBar.h"

void UEnemyHealthBarWidget::SetHealthPercent(float Percent)
{
	HealthBar->SetPercent(Percent);
}
