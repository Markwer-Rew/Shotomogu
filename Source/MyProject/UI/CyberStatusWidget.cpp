#include "UI/CyberStatusWidget.h"

#include "AtributeSets/BasicAttributeSet.h"
#include "Brushes/SlateColorBrush.h"
#include "CharacterBase.h"
#include "Fonts/SlateFontInfo.h"
#include "GameplayEffect.h"
#include "GameplayTagContainer.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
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
		static const FSlateFontInfo Font = MakeFont(34, FLinearColor(0.15f, 0.0f, 0.01f));
		return Font;
	}

	const FSlateFontInfo& HealthSmallFont()
	{
		static const FSlateFontInfo Font = MakeFont(17, FLinearColor(0.12f, 0.0f, 0.01f));
		return Font;
	}

	const FSlateFontInfo& CooldownBigFont()
	{
		static const FSlateFontInfo Font = MakeFont(21, FLinearColor(0.0f, 0.06f, 0.1f));
		return Font;
	}

	const FSlateFontInfo& CooldownSmallFont()
	{
		static const FSlateFontInfo Font = MakeFont(12, FLinearColor(0.0f, 0.05f, 0.09f));
		return Font;
	}

	const FSlateFontInfo& LabelFont()
	{
		static const FSlateFontInfo Font = MakeFont(10, FLinearColor(0.02f, 0.0f, 0.0f));
		return Font;
	}

	const FSlateFontInfo& GlyphFont()
	{
		static const FSlateFontInfo Font = MakeFont(30, FLinearColor(0.18f, 0.0f, 0.01f));
		return Font;
	}
}

/** Custom-painted HUD: chamfered neon bars, ID plate, tick marks and readouts. */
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
		return FVector2D(960.0, 112.0);
	}

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override
	{
		const FLinearColor HealthCore(0.95f, 0.05f, 0.10f, 1.0f);
		const FLinearColor HealthHot(1.0f, 0.48f, 0.46f, 1.0f);
		const FLinearColor HealthDim(0.30f, 0.004f, 0.015f, 1.0f);
		const FLinearColor HealthLine(0.92f, 0.12f, 0.17f, 1.0f);
		const FLinearColor DashCore(0.02f, 0.62f, 0.95f, 1.0f);
		const FLinearColor DashHot(0.55f, 0.97f, 1.0f, 1.0f);
		const FLinearColor DashDim(0.0f, 0.08f, 0.16f, 1.0f);
		const FLinearColor DashLine(0.10f, 0.78f, 1.0f, 1.0f);
		const FLinearColor PlateFill(0.015f, 0.018f, 0.022f, 0.88f);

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
		auto Gradient = [&OutDrawElements, &Geometry](float X, float Y, float W, float H,
			const FLinearColor& Left, const FLinearColor& Middle, const FLinearColor& Right, int32 Layer)
		{
			if (W <= 0.1f)
			{
				return;
			}
			TArray<FSlateGradientStop> Stops;
			Stops.Emplace(FVector2f(0.0f, 0.0f), Left);
			Stops.Emplace(FVector2f(W * 0.55f, H * 0.5f), Middle);
			Stops.Emplace(FVector2f(W, H * 0.5f), Right);
			FSlateDrawElement::MakeGradient(OutDrawElements, Layer, Geometry(X, Y, W, H), MoveTemp(Stops),
				Orient_Horizontal, ESlateDrawEffect::None);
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

		auto DrawBar = [&](float X, float Y, float W, float H, float Percent, const FLinearColor& Core,
			const FLinearColor& Hot, const FLinearColor& Dim, const FLinearColor& LineColor)
		{
			Box(X - 4.0f, Y - 4.0f, W + 8.0f, H + 8.0f, Core.CopyWithNewOpacity(0.055f), LayerId);
			Box(X - 2.0f, Y - 2.0f, W + 4.0f, H + 4.0f, Core.CopyWithNewOpacity(0.10f), LayerId);
			Box(X, Y, W, H, FLinearColor(0.008f, 0.010f, 0.014f, 0.88f), LayerId + 1);

			if (Percent > 0.001f)
			{
				const float FillWidth = W * Percent;
				Gradient(X, Y, FillWidth, H, Hot, Core, Dim, LayerId + 2);
				Box(X, Y, FillWidth, 2.0f, Hot.CopyWithNewOpacity(0.92f), LayerId + 3);
				Box(X, Y + H - 1.0f, FillWidth, 1.0f, Core.CopyWithNewOpacity(0.75f), LayerId + 3);
				Box(X + FillWidth - 2.0f, Y, 2.0f, H, Hot, LayerId + 3);
				for (float Scan = Y + 4.0f; Scan < Y + H - 2.0f; Scan += 5.0f)
				{
					Box(X, Scan, FillWidth, 1.0f, FLinearColor(0.0f, 0.0f, 0.0f, 0.16f), LayerId + 4);
				}
			}

			for (float Segment = X + 56.0f; Segment < X + W - 4.0f; Segment += 56.0f)
			{
				Box(Segment, Y, 1.0f, H, FLinearColor(0.0f, 0.0f, 0.0f, 0.38f), LayerId + 4);
			}

			const float Corner = FMath::Min(10.0f, H * 0.45f);
			Line({{X, Y}, {X + W, Y}, {X + W, Y + H}, {X, Y + H}, {X, Y}}, LineColor.CopyWithNewOpacity(0.55f), 1.0f, LayerId + 5);
			Line({{X, Y}, {X + Corner, Y}}, LineColor, 2.0f, LayerId + 6);
			Line({{X + W - Corner, Y + H}, {X + W, Y + H}}, LineColor, 2.0f, LayerId + 6);
			Line({{X, Y}, {X, Y + H}}, LineColor.CopyWithNewOpacity(0.75f), 2.0f, LayerId + 6);
		};

		// ID plate with chamfered corners.
		Box(3.0f, 16.0f, 54.0f, 46.0f, PlateFill, LayerId);
		Line({{0.0f, 28.0f}, {14.0f, 14.0f}, {58.0f, 14.0f}, {58.0f, 52.0f}, {46.0f, 66.0f}, {0.0f, 66.0f}, {0.0f, 28.0f}},
			HealthLine, 1.5f, LayerId + 3);
		Text(TEXT("1"), GlyphFont(), 22.0f, 19.0f, HealthHot.CopyWithNewOpacity(0.9f), LayerId + 5);

		// Small stepped marks under the vitals bar.
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const float TickHeight = 10.0f - Index * 2.0f;
			Box(76.0f + Index * 8.0f, 52.0f + (10.0f - TickHeight), 4.0f, TickHeight,
				HealthLine.CopyWithNewOpacity(0.9f - Index * 0.12f), LayerId + 2);
		}

		Text(TEXT("VITALS // CORE"), LabelFont(), 66.0f, 0.0f, HealthLine.CopyWithNewOpacity(0.85f), LayerId + 5);
		DrawBar(74.0f, 26.0f, 600.0f, 20.0f, HealthPercent, HealthCore, HealthHot, HealthDim, HealthLine);

		const FString HealthValue = FString::Printf(TEXT("%d"), FMath::RoundToInt(Health));
		const FString HealthMax = FString::Printf(TEXT("%d"), FMath::RoundToInt(MaxHealth));
		Text(HealthValue, HealthBigFont(), 700.0f, 12.0f, HealthHot.CopyWithNewOpacity(0.25f), LayerId + 4);
		Text(HealthValue, HealthBigFont(), 699.0f, 11.0f, HealthHot, LayerId + 5);
		Text(TEXT("/"), HealthSmallFont(), 782.0f, 30.0f, HealthLine.CopyWithNewOpacity(0.6f), LayerId + 5);
		Text(HealthMax, HealthSmallFont(), 795.0f, 28.0f, HealthLine.CopyWithNewOpacity(0.62f), LayerId + 5);

		Text(bDashReady ? TEXT("DASH // READY") : TEXT("DASH // RECHARGE"), LabelFont(), 76.0f, 68.0f,
			DashLine.CopyWithNewOpacity(0.8f), LayerId + 5);
		DrawBar(74.0f, 84.0f, 470.0f, 13.0f, DashPercent, DashCore, DashHot, DashDim, DashLine);
		if (bDashReady)
		{
			Text(TEXT("READY"), CooldownBigFont(), 556.0f, 72.0f, DashHot, LayerId + 5);
		}
		else
		{
			Text(FString::Printf(TEXT("%.1f"), CooldownRemaining), CooldownBigFont(), 556.0f, 72.0f,
				DashHot.CopyWithNewOpacity(0.92f), LayerId + 5);
			Text(TEXT("SEC"), CooldownSmallFont(), 610.0f, 79.0f, DashLine.CopyWithNewOpacity(0.55f), LayerId + 5);
		}
		Line({{74.0f, 101.0f}, {544.0f, 101.0f}}, DashLine.CopyWithNewOpacity(0.20f), 1.0f, LayerId + 1);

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
