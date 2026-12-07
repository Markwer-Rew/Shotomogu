#include "UI/DamageNumberActor.h"

#include "Engine/Canvas.h"
#include "Engine/CanvasRenderTarget2D.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	/** Digits color: #F5770A. */
	const FColor DamageDigitColor(0xF5, 0x77, 0x0A, 0xFF);

	/** Badge color: #FAAE6B. */
	const FColor DamageBadgeColor(0xFA, 0xAE, 0x6B, 0xFF);

	/** Dark outline around the digits. */
	const FColor DamageOutlineColor(0x2A, 0x0E, 0x00, 0xFF);

	const int32 CanvasWidth = 512;
	const int32 CanvasHeight = 256;

	bool IsInsideStar(const TArray<FVector2D>& Polygon, const FVector2D& Point)
	{
		bool bInside = false;
		for (int32 Index = 0, Previous = Polygon.Num() - 1; Index < Polygon.Num(); Previous = Index++)
		{
			const FVector2D& A = Polygon[Index];
			const FVector2D& B = Polygon[Previous];
			if (((A.Y > Point.Y) != (B.Y > Point.Y)) &&
				(Point.X < (B.X - A.X) * (Point.Y - A.Y) / (B.Y - A.Y) + A.X))
			{
				bInside = !bInside;
			}
		}
		return bInside;
	}

	/** Builds a white ten pointed star texture with an alpha mask. */
	UTexture2D* BuildStarTexture()
	{
		const int32 Size = 256;
		UTexture2D* Texture = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8);
		if (!Texture)
		{
			return nullptr;
		}

		Texture->SRGB = true;
		Texture->Filter = TF_Bilinear;
		Texture->NeverStream = true;

		const float Center = Size * 0.5f;
		const float OuterRadius = Size * 0.47f;
		const float InnerRadius = OuterRadius * 0.46f;
		const int32 PointCount = 10;

		TArray<FVector2D> Polygon;
		Polygon.Reserve(PointCount * 2);
		for (int32 Index = 0; Index < PointCount * 2; ++Index)
		{
			const float Angle = -HALF_PI + Index * PI / PointCount;
			const float Radius = (Index % 2 == 0) ? OuterRadius : InnerRadius;
			Polygon.Add(FVector2D(Center + FMath::Cos(Angle) * Radius, Center + FMath::Sin(Angle) * Radius));
		}

		FTexture2DMipMap& Mip = Texture->GetPlatformData()->Mips[0];
		FColor* Pixels = static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));

		static const float SampleOffsets[2] = { 0.25f, 0.75f };
		for (int32 Y = 0; Y < Size; ++Y)
		{
			for (int32 X = 0; X < Size; ++X)
			{
				int32 Hits = 0;
				for (const float OffsetY : SampleOffsets)
				{
					for (const float OffsetX : SampleOffsets)
					{
						if (IsInsideStar(Polygon, FVector2D(X + OffsetX, Y + OffsetY)))
						{
							++Hits;
						}
					}
				}
				const uint8 Alpha = static_cast<uint8>(255 * Hits / 4);
				Pixels[Y * Size + X] = FColor(255, 255, 255, Alpha);
			}
		}

		Mip.BulkData.Unlock();
		Texture->UpdateResource();
		return Texture;
	}

	UTexture2D* GetStarTexture()
	{
		static TStrongObjectPtr<UTexture2D> StarTexture;
		if (!StarTexture.IsValid())
		{
			StarTexture.Reset(BuildStarTexture());
		}
		return StarTexture.Get();
	}

	UMaterialInterface* GetBadgeBaseMaterial()
	{
		static TStrongObjectPtr<UMaterialInterface> BaseMaterial;
		if (!BaseMaterial.IsValid())
		{
			BaseMaterial.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent")));
		}
		return BaseMaterial.Get();
	}
}

ADamageNumberActor::ADamageNumberActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	Badge = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Badge"));
	SetRootComponent(Badge);
	Badge->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Badge->SetGenerateOverlapEvents(false);
	Badge->SetCastShadow(false);
	Badge->bUseAsyncCooking = false;
	Badge->SetTranslucentSortPriority(50);

	InitialLifeSpan = 0.0f;
}

void ADamageNumberActor::Init(float InDamage, bool bInCritical, const FVector& InDrift)
{
	Drift = InDrift;
	bCritical = bInCritical;
	BaseWorldSize = bInCritical ? CriticalWorldSize : NormalWorldSize;

	const int32 RoundedDamage = FMath::Max(0, FMath::RoundToInt(InDamage));
	DisplayString = FString::Printf(TEXT("%d"), RoundedDamage);

	DigitColor = FLinearColor::FromSRGBColor(DamageDigitColor);
	OutlineColor = FLinearColor::FromSRGBColor(DamageOutlineColor);
	BadgeColor = FLinearColor::FromSRGBColor(DamageBadgeColor);

	// Star + outlined digits are rendered once into a render target.
	CanvasTarget = UCanvasRenderTarget2D::CreateCanvasRenderTarget2D(this, UCanvasRenderTarget2D::StaticClass(), CanvasWidth, CanvasHeight);
	if (CanvasTarget)
	{
		CanvasTarget->ClearColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.0f);
		CanvasTarget->OnCanvasRenderTargetUpdate.AddDynamic(this, &ADamageNumberActor::HandleCanvasUpdate);
		CanvasTarget->UpdateResource();
	}

	PlaneHeight = BaseWorldSize * (static_cast<float>(CanvasHeight) / TextPixelHeight);
	PlaneWidth = PlaneHeight * (static_cast<float>(CanvasWidth) / static_cast<float>(CanvasHeight));

	if (Badge)
	{
		// Unit quad facing +X, scaled to the requested world size.
		TArray<FVector> Vertices;
		TArray<int32> Triangles;
		TArray<FVector> Normals;
		TArray<FVector2D> UVs;
		TArray<FLinearColor> Colors;
		TArray<FProcMeshTangent> Tangents;

		Vertices.Add(FVector(0.0f, -0.5f, -0.5f));
		Vertices.Add(FVector(0.0f, 0.5f, -0.5f));
		Vertices.Add(FVector(0.0f, 0.5f, 0.5f));
		Vertices.Add(FVector(0.0f, -0.5f, 0.5f));

		UVs.Add(FVector2D(1.0f, 1.0f));
		UVs.Add(FVector2D(0.0f, 1.0f));
		UVs.Add(FVector2D(0.0f, 0.0f));
		UVs.Add(FVector2D(1.0f, 0.0f));

		Normals.Init(FVector::ForwardVector, 4);
		Colors.Init(FLinearColor::White, 4);
		Tangents.Init(FProcMeshTangent(FVector::RightVector, false), 4);

		Triangles.Add(0); Triangles.Add(1); Triangles.Add(2);
		Triangles.Add(0); Triangles.Add(2); Triangles.Add(3);
		// Back face, just in case the camera ends up behind the quad.
		Triangles.Add(0); Triangles.Add(2); Triangles.Add(1);
		Triangles.Add(0); Triangles.Add(3); Triangles.Add(2);

		Badge->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, false);
		Badge->SetRelativeScale3D(FVector(1.0f, PlaneWidth, PlaneHeight));

		if (UMaterialInterface* BaseMaterial = GetBadgeBaseMaterial())
		{
			BadgeMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
			if (BadgeMaterial)
			{
				BadgeMaterial->SetTextureParameterValue(TEXT("SlateUI"), CanvasTarget);
				BadgeMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
				BadgeMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), FLinearColor::White);
				Badge->SetMaterial(0, BadgeMaterial);
			}
		}
	}
}

void ADamageNumberActor::HandleCanvasUpdate(UCanvas* Canvas, int32 Width, int32 Height)
{
	if (!Canvas)
	{
		return;
	}

	// Star badge, kept square and centered.
	const float StarSize = static_cast<float>(Height);
	const FVector2D StarPosition((Width - StarSize) * 0.5f, 0.0f);
	if (UTexture2D* StarTexture = GetStarTexture())
	{
		Canvas->K2_DrawTexture(StarTexture, StarPosition, FVector2D(StarSize, StarSize),
			FVector2D::ZeroVector, FVector2D::UnitVector, BadgeColor, BLEND_Translucent, 0.0f, FVector2D::ZeroVector);
	}

	UFont* Font = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/RobotoDistanceField"));
	if (!Font)
	{
		return;
	}

	static const FVector2D OutlineOffsets[8] = {
		FVector2D(-4.0f, 0.0f), FVector2D(4.0f, 0.0f), FVector2D(0.0f, -4.0f), FVector2D(0.0f, 4.0f),
		FVector2D(-3.0f, -3.0f), FVector2D(3.0f, -3.0f), FVector2D(-3.0f, 3.0f), FVector2D(3.0f, 3.0f)
	};

	const auto DrawOutlinedText = [&](const FString& Text, float CenterY, float PixelHeight)
	{
		float TextWidth = 0.0f;
		float TextHeight = 0.0f;
		UCanvas::StrLen(Font, Text, TextWidth, TextHeight, false, Canvas->Canvas);
		const float TextScale = PixelHeight / FMath::Max(1.0f, TextHeight);
		const FVector2D Center(Width * 0.5f, CenterY);

		for (const FVector2D& Offset : OutlineOffsets)
		{
			Canvas->K2_DrawText(Font, Text, Center + Offset, FVector2D(TextScale, TextScale),
				OutlineColor, 0.0f, FLinearColor::Transparent, FVector2D::ZeroVector, true, true, false, FLinearColor::Black);
		}

		Canvas->K2_DrawText(Font, Text, Center, FVector2D(TextScale, TextScale),
			DigitColor, 0.0f, FLinearColor::Transparent, FVector2D::ZeroVector, true, true, false, FLinearColor::Black);
	};

	if (bCritical)
	{
		DrawOutlinedText(TEXT("CRIT"), Height * 0.34f, CritLabelPixelHeight);
		DrawOutlinedText(DisplayString, Height * 0.64f, TextPixelHeight);
	}
	else
	{
		DrawOutlinedText(DisplayString, Height * 0.52f, TextPixelHeight);
	}
}

void ADamageNumberActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Age += DeltaSeconds;

	const float PopAlpha = FMath::Clamp(Age / FMath::Max(0.01f, PopDuration), 0.0f, 1.0f);
	const float StartScale = 1.35f;
	const float Scale = FMath::Lerp(StartScale, 1.0f, PopAlpha);

	if (Badge)
	{
		Badge->SetRelativeScale3D(FVector(1.0f, PlaneWidth * Scale, PlaneHeight * Scale));
	}

	const float FadeAlpha = Age <= FadeStartTime
		? 1.0f
		: FMath::Clamp(1.0f - (Age - FadeStartTime) / FMath::Max(0.01f, LifeTime - FadeStartTime), 0.0f, 1.0f);

	if (BadgeMaterial)
	{
		BadgeMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), FLinearColor(1.0f, 1.0f, 1.0f, FadeAlpha));
	}

	AddActorWorldOffset((FVector(0.0f, 0.0f, RiseSpeed) + Drift) * DeltaSeconds);

	// Keep the digits facing the camera.
	if (UWorld* World = GetWorld())
	{
		if (APlayerController* PlayerController = World->GetFirstPlayerController())
		{
			FVector CameraLocation;
			FRotator CameraRotation;
			PlayerController->GetPlayerViewPoint(CameraLocation, CameraRotation);
			SetActorRotation((CameraLocation - GetActorLocation()).Rotation());
		}
	}

	if (Age >= LifeTime)
	{
		Destroy();
	}
}
