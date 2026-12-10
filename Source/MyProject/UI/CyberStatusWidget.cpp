#include "UI/CyberStatusWidget.h"

#include "AtributeSets/BasicAttributeSet.h"
#include "Brushes/SlateColorBrush.h"
#include "CharacterBase.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Application/SlateApplication.h"
#include "GameplayEffect.h"
#include "GameplayTagContainer.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Types/SlateEnums.h"
#include "Widgets/SLeafWidget.h"

namespace
{
	const FSlateColorBrush WhiteBrush(FLinearColor::White);

	FSlateFontInfo MakeFont(int32 Size, const FLinearColor& Outline)
	{
		const FFontOutlineSettings OutlineSettings(1, Outline);
		return FSlateFontInfo(FPaths::EngineContentDir() / TEXT("Slate/Fonts/DroidSansMono.ttf"),
			static_cast<float>(Size), EFontHinting::Default, OutlineSettings);
	}

	const FSlateFontInfo& HealthBigFont()
	{
		static const FSlateFontInfo Font = MakeFont(42, FLinearColor(0.15f, 0.0f, 0.01f));
		return Font;
	}

	const FSlateFontInfo& HealthSmallFont()
	{
		static const FSlateFontInfo Font = MakeFont(19, FLinearColor(0.12f, 0.0f, 0.01f));
		return Font;
	}

	const FSlateFontInfo& DashBigFont()
	{
		static const FSlateFontInfo Font = MakeFont(25, FLinearColor(0.0f, 0.06f, 0.1f));
		return Font;
	}

	const FSlateFontInfo& LabelFont()
	{
		static const FSlateFontInfo Font = MakeFont(16, FLinearColor(0.02f, 0.0f, 0.0f));
		return Font;
	}
}

/** Angular HUD for health and dash cooldown. */
class SCyberStatusBars : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SCyberStatusBars) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs) {}

	void SetStats(float InHealth, float InMaxHealth, float InCooldownRemaining, float InCooldownDuration)
	{
		const bool bChanged = !FMath::IsNearlyEqual(Health, InHealth, 0.05f) ||
			!FMath::IsNearlyEqual(MaxHealth, InMaxHealth, 0.05f) ||
			!FMath::IsNearlyEqual(CooldownRemaining, InCooldownRemaining, 0.01f) ||
			!FMath::IsNearlyEqual(CooldownDuration, InCooldownDuration, 0.01f);

		Health = InHealth;
		MaxHealth = InMaxHealth;
		CooldownRemaining = InCooldownRemaining;
		CooldownDuration = InCooldownDuration;

		if (bChanged)
		{
			Invalidate(EInvalidateWidgetReason::Paint);
		}
	}

	virtual FVector2D ComputeDesiredSize(float) const override
	{
		return FVector2D(1080.0, 132.0);
	}

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override
	{
		const FLinearColor HealthCore(0.90f, 0.04f, 0.09f, 1.0f);
		const FLinearColor HealthHot(1.0f, 0.42f, 0.42f, 1.0f);
		const FLinearColor HealthLine(0.72f, 0.09f, 0.13f, 1.0f);
		const FLinearColor DashCore(0.03f, 0.62f, 0.92f, 1.0f);
		const FLinearColor DashHot(0.55f, 0.97f, 1.0f, 1.0f);
		const FLinearColor DashLine(0.08f, 0.55f, 0.75f, 1.0f);

		auto Geometry = [&AllottedGeometry](float X, float Y, float W, float H)
		{
			return AllottedGeometry.ToPaintGeometry(FVector2f(FMath::Max(W, 0.1f), FMath::Max(H, 0.1f)),
				FSlateLayoutTransform(FVector2f(X, Y)));
		};
		auto Box = [&OutDrawElements, &Geometry](float X, float Y, float W, float H, const FLinearColor& Color, int32 Layer)
		{
			if (W <= 0.0f || H <= 0.0f || Color.A <= 0.0f)
			{
				return;
			}
			FSlateDrawElement::MakeBox(OutDrawElements, Layer, Geometry(X, Y, W, H), &WhiteBrush,
				ESlateDrawEffect::None, Color);
		};
		auto Line = [&OutDrawElements, &AllottedGeometry](TArray<FVector2f> Points, const FLinearColor& Color,
			float Thickness, int32 Layer)
		{
			FSlateDrawElement::MakeLines(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(), MoveTemp(Points),
				ESlateDrawEffect::None, Color, true, Thickness);
		};
		auto Text = [&OutDrawElements, &Geometry](const FString& String, const FSlateFontInfo& Font, float X, float Y,
			const FLinearColor& Color, int32 Layer)
		{
			FSlateDrawElement::MakeText(OutDrawElements, Layer, Geometry(X, Y, 360.0f, Font.Size * 1.6f), String,
				Font, ESlateDrawEffect::None, Color);
		};

		const float HealthPercent = MaxHealth > 0.0f ? FMath::Clamp(Health / MaxHealth, 0.0f, 1.0f) : 0.0f;
		const bool bDashReady = CooldownRemaining <= 0.01f;
		const float DashPercent = bDashReady
			? 1.0f
			: (CooldownDuration > 0.0f ? FMath::Clamp(1.0f - CooldownRemaining / CooldownDuration, 0.0f, 1.0f) : 0.0f);

		auto DrawBar = [&](float X, float Y, float W, float H, float Percent, const FLinearColor& FillColor,
			const FLinearColor& LineColor)
		{
			Box(X, Y, W, H, FLinearColor(0.010f, 0.012f, 0.016f, 0.86f), LayerId + 1);

			if (Percent > 0.001f)
			{
				const float InnerWidth = W - 4.0f;
				Box(X + 2.0f, Y + 2.0f, InnerWidth * Percent, H - 4.0f, FillColor, LayerId + 2);
			}

			// Chamfered frame: cut top-right and bottom-left corners.
			const float Cut = FMath::Min(8.0f, H * 0.4f);
			Line({{X + Cut, Y}, {X + W, Y}, {X + W, Y + H - Cut}, {X + W - Cut, Y + H}, {X, Y + H}, {X, Y + Cut}, {X + Cut, Y}},
				LineColor.CopyWithNewOpacity(0.8f), 1.0f, LayerId + 5);
			Line({{X, Y + Cut}, {X + Cut, Y}}, LineColor, 1.5f, LayerId + 6);
			Line({{X + W - Cut, Y + H}, {X + W, Y + H - Cut}}, LineColor, 1.5f, LayerId + 6);
		};

		Text(TEXT("HP"), LabelFont(), 0.0f, 0.0f, HealthLine.CopyWithNewOpacity(0.8f), LayerId + 5);
		DrawBar(0.0f, 25.0f, 800.0f, 30.0f, HealthPercent, HealthCore, HealthLine);

		const FString HealthValue = FString::Printf(TEXT("%d"), FMath::RoundToInt(Health));
		const FString HealthMax = FString::Printf(TEXT("%d"), FMath::RoundToInt(MaxHealth));
		constexpr float HealthValueX = 839.0f;
		const float HealthValueWidth = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()
			->Measure(HealthValue, HealthBigFont()).X;
		Text(HealthValue, HealthBigFont(), HealthValueX + 1.0f, 6.0f, HealthHot.CopyWithNewOpacity(0.25f), LayerId + 4);
		Text(HealthValue, HealthBigFont(), HealthValueX, 5.0f, HealthHot, LayerId + 5);
		Text(HealthMax, HealthSmallFont(), HealthValueX + HealthValueWidth + 3.0f, 7.0f, HealthHot, LayerId + 5);

		Text(TEXT("DASH"), LabelFont(), 0.0f, 66.0f, DashLine.CopyWithNewOpacity(0.75f), LayerId + 5);
		DrawBar(0.0f, 92.0f, 620.0f, 23.0f, DashPercent, DashCore, DashLine);
		Text(bDashReady ? TEXT("READY") : FString::Printf(TEXT("%.1fs"), CooldownRemaining), DashBigFont(),
			642.0f, 79.0f, bDashReady ? DashHot : DashHot.CopyWithNewOpacity(0.88f), LayerId + 5);

		return LayerId + 6;
	}

private:
	float Health = 0.0f;
	float MaxHealth = 0.0f;
	float CooldownRemaining = 0.0f;
	float CooldownDuration = 0.0f;
};

TSharedRef<SWidget> UCyberStatusWidget::RebuildWidget()
{
	if (!Bars.IsValid())
	{
		SAssignNew(Bars, SCyberStatusBars);
	}
	return Bars.ToSharedRef();
}

void UCyberStatusWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	Bars.Reset();
	Super::ReleaseSlateResources(bReleaseChildren);
}

void UCyberStatusWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	Character = Cast<ACharacterBase>(GetOwningPlayerPawn());
}

void UCyberStatusWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!Character.IsValid())
	{
		Character = Cast<ACharacterBase>(GetOwningPlayerPawn());
	}

	static const FGameplayTag DashCooldownTag = FGameplayTag::RequestGameplayTag(TEXT("Cooldown.Dash"));
	float Health = 0.0f;
	float MaxHealth = 0.0f;
	float CooldownRemaining = 0.0f;
	float CooldownDuration = 0.0f;

	if (const ACharacterBase* Player = Character.Get())
	{
		if (const UAbilitySystemComponent* AbilitySystem = Player->GetAbilitySystemComponent())
		{
			Health = AbilitySystem->GetNumericAttribute(UBasicAttributeSet::GetHealthAttribute());
			MaxHealth = AbilitySystem->GetNumericAttribute(UBasicAttributeSet::GetMaxHealthAttribute());

			FGameplayTagContainer CooldownTags;
			CooldownTags.AddTag(DashCooldownTag);
			const TArray<TPair<float, float>> ActiveCooldowns = AbilitySystem->GetActiveEffectsTimeRemainingAndDuration(
				FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(CooldownTags));
			if (!ActiveCooldowns.IsEmpty())
			{
				CooldownRemaining = ActiveCooldowns[0].Key;
				CooldownDuration = ActiveCooldowns[0].Value;
			}
		}
	}

	if (Bars.IsValid())
	{
		Bars->SetStats(Health, MaxHealth, CooldownRemaining, CooldownDuration);
	}
}
