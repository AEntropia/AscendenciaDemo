#pragma once

#include "Blueprint/UserWidget.h"
#include "AscDefeatWidget.generated.h"

class UButton;

UCLASS()
class ASCENDENCIA_API UAscDefeatWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UButton* GetRetryButton() const { return RetryButton; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UButton> RetryButton;

	UFUNCTION()
	void Retry();
};
