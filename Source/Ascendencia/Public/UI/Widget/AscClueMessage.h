#pragma once

#include "Blueprint/UserWidget.h"
#include "AscClueMessage.generated.h"

class UTextBlock;

UCLASS()
class ASCENDENCIA_API UAscClueMessage : public UUserWidget
{
	GENERATED_BODY()
public:
	void ShowText(const FText& Text);
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
private:
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Label;
};
