#pragma once

#include "Blueprint/UserWidget.h"
#include "StandStatsWidget.generated.h"

class ACharacterBase;
class UTextBlock;

UCLASS()
class UStandStatsWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void RefreshStats();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> StatRows;

	TWeakObjectPtr<ACharacterBase> Character;
};
