#pragma once

#include "Blueprint/UserWidget.h"
#include "CyberStatusWidget.generated.h"

class SCyberStatusBars;
class ACharacterBase;

/** Cyberpunk-style health bar and dash cooldown display with custom Slate painting. */
UCLASS()
class MYPROJECT_API UCyberStatusWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	TSharedPtr<SCyberStatusBars> Bars;
	TWeakObjectPtr<ACharacterBase> Character;
};
