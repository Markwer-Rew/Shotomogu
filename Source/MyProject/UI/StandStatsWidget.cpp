#include "UI/StandStatsWidget.h"

#include "Blueprint/WidgetTree.h"
#include "CharacterBase.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

#define LOCTEXT_NAMESPACE "StandStats"

TSharedRef<SWidget> UStandStatsWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		auto* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Panel->SetPadding(FMargin(12.0f, 9.0f));
		Panel->SetBrushColor(FLinearColor(0.05f, 0.07f, 0.1f, 0.86f));
		WidgetTree->RootWidget = Panel;

		auto* Rows = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Panel->SetContent(Rows);
		auto* Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Title->SetText(LOCTEXT("Title", "STAND UPGRADES"));
		FSlateFontInfo Font = Title->GetFont();
		Font.Size = 14;
		Title->SetFont(Font);
		Rows->AddChildToVerticalBox(Title)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 5.0f));

		Font.Size = 14;
		for (int32 Index = 0; Index < static_cast<int32>(EStandUpgrade::Count); ++Index)
		{
			const FName RowName(*FString::Printf(TEXT("StandStat_%d"), Index));
			auto* Row = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), RowName);
			Row->SetFont(Font);
			Rows->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, 1.0f));
			StatRows.Add(Row);
		}
		RefreshStats();
	}

	return Super::RebuildWidget();
}

void UStandStatsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	Character = Cast<ACharacterBase>(GetOwningPlayerPawn());
	if (ACharacterBase* Player = Character.Get())
	{
		Player->OnStandUpgradesChanged.AddUObject(this, &UStandStatsWidget::RefreshStats);
	}
	RefreshStats();
}

void UStandStatsWidget::NativeDestruct()
{
	if (ACharacterBase* Player = Character.Get())
	{
		Player->OnStandUpgradesChanged.RemoveAll(this);
	}
	Character.Reset();
	Super::NativeDestruct();
}

void UStandStatsWidget::RefreshStats()
{
	const FText Labels[] = {
		LOCTEXT("ShotDamage", "Primary shot damage"),
		LOCTEXT("MaxHealth", "Max health"),
		LOCTEXT("MoveSpeed", "Move speed"),
		LOCTEXT("Cooldown", "Ability cooldowns"),
		LOCTEXT("DamageTaken", "Damage taken")
	};
	static_assert(UE_ARRAY_COUNT(Labels) == static_cast<int32>(EStandUpgrade::Count));

	const ACharacterBase* Player = Character.Get();
	for (int32 Index = 0; Index < StatRows.Num(); ++Index)
	{
		const EStandUpgrade Upgrade = static_cast<EStandUpgrade>(Index);
		const int32 Percent = Player ? Player->GetStandUpgradePercent(Upgrade) : 0;
		const bool bReduction = Upgrade == EStandUpgrade::CooldownReduction || Upgrade == EStandUpgrade::DamageReduction;
		const FText Format = bReduction ? LOCTEXT("Reduction", "{0}  −{1}%") : LOCTEXT("Increase", "{0}  +{1}%");
		StatRows[Index]->SetText(FText::Format(Format, Labels[Index], FText::AsNumber(Percent)));
		const bool bLatestPurchase = Player && Player->GetLastStandUpgrade() == Upgrade;
		StatRows[Index]->SetColorAndOpacity(bLatestPurchase ? FLinearColor(0.5f, 1.0f, 0.64f) : FLinearColor::White);
	}
}

#undef LOCTEXT_NAMESPACE
