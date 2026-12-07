#include "UI/DamageNumberActor.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	/** Digits color: #F5770A. */
	const FColor DamageDigitColor(0xF5, 0x77, 0x0A, 0xFF);

	/** Badge color: #FAAE6B. */
	const FColor DamageBadgeColor(0xFA, 0xAE, 0x6B, 0xFF);

	/** Dark outline behind the digits, keeps them readable on the light badge. */
	const FColor DamageOutlineColor(0x2A, 0x0E, 0x00, 0xFF);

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

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// Ten pointed star badge behind the digits.
	Badge = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Badge"));
	Badge->SetupAttachment(Root);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneAsset(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (PlaneAsset.Succeeded())
	{
		Badge->SetStaticMesh(PlaneAsset.Object);
	}
	Badge->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Badge->SetGenerateOverlapEvents(false);
	Badge->SetCastShadow(false);
	Badge->SetTranslucentSortPriority(5);
	Badge->SetRelativeLocation(FVector(-2.0f, 0.0f, 0.0f));

	// The plane faces +Z by default; make it face the actor forward (+X) with texture up (+Y) pointing up (+Z).
	const FQuat FaceForward = FQuat::FindBetweenNormals(FVector::UpVector, FVector::ForwardVector);
	const FVector FacingUp = FaceForward.RotateVector(FVector::RightVector);
	const FQuat TwistToUp = FQuat::FindBetweenNormals(FacingUp, FVector::UpVector);
	Badge->SetRelativeRotation(TwistToUp * FaceForward);

	// Dark offset copy behind the number acts as a chunky outline/shadow.
	OutlineText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("OutlineText"));
	OutlineText->SetupAttachment(Root);
	OutlineText->SetRelativeLocation(FVector(0.0f, 1.4f, -1.4f));
	OutlineText->SetHorizontalAlignment(EHTA_Center);
	OutlineText->SetVerticalAlignment(EVRTA_TextCenter);
	OutlineText->SetTextRenderColor(DamageOutlineColor);
	OutlineText->SetCastShadow(false);
	OutlineText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	OutlineText->SetGenerateOverlapEvents(false);
	OutlineText->SetTranslucentSortPriority(10);

	FillText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("FillText"));
	FillText->SetupAttachment(Root);
	FillText->SetHorizontalAlignment(EHTA_Center);
	FillText->SetVerticalAlignment(EVRTA_TextCenter);
	FillText->SetTextRenderColor(DamageDigitColor);
	FillText->SetCastShadow(false);
	FillText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FillText->SetGenerateOverlapEvents(false);
	FillText->SetTranslucentSortPriority(11);

	InitialLifeSpan = 0.0f;
}

void ADamageNumberActor::Init(float InDamage, bool bInCritical, const FVector& InDrift)
{
	Damage = InDamage;
	bCritical = bInCritical;
	Drift = InDrift;

	const int32 RoundedDamage = FMath::Max(0, FMath::RoundToInt(Damage));
	const FString DisplayString = bCritical
		? FString::Printf(TEXT("CRIT %d"), RoundedDamage)
		: FString::Printf(TEXT("%d"), RoundedDamage);

	BaseWorldSize = bCritical ? CriticalWorldSize : NormalWorldSize;

	const FText DisplayText = FText::FromString(DisplayString);
	FillText->SetText(DisplayText);
	OutlineText->SetText(DisplayText);
	FillText->SetWorldSize(BaseWorldSize);
	OutlineText->SetWorldSize(BaseWorldSize + 3.0f);
	FillText->SetTextRenderColor(DamageDigitColor);
	OutlineText->SetTextRenderColor(DamageOutlineColor);

	// Badge sized to hug the digits.
	const float EstimatedTextWidth = DisplayString.Len() * BaseWorldSize * 0.36f;
	BadgeWorldSize = FMath::Max(BaseWorldSize * 2.0f, EstimatedTextWidth * 1.05f);
	if (Badge)
	{
		Badge->SetRelativeScale3D(FVector(BadgeWorldSize / 100.0f));
	}

	if (UMaterialInterface* BaseMaterial = GetBadgeBaseMaterial())
	{
		BadgeMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (BadgeMaterial)
		{
			BadgeMaterial->SetTextureParameterValue(TEXT("SlateUI"), GetStarTexture());
			BadgeMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			BadgeMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), FLinearColor::FromSRGBColor(DamageBadgeColor));
			Badge->SetMaterial(0, BadgeMaterial);
		}
	}
}

void ADamageNumberActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Age += DeltaSeconds;

	const float PopAlpha = FMath::Clamp(Age / FMath::Max(0.01f, PopDuration), 0.0f, 1.0f);
	const float StartScale = bCritical ? 1.55f : 1.3f;
	const float Scale = FMath::Lerp(StartScale, 1.0f, PopAlpha);

	const float FadeAlpha = Age <= FadeStartTime
		? 1.0f
		: FMath::Clamp(1.0f - (Age - FadeStartTime) / FMath::Max(0.01f, LifeTime - FadeStartTime), 0.0f, 1.0f);

	const uint8 AlphaByte = static_cast<uint8>(FMath::RoundToInt(FadeAlpha * 255.0f));

	FillText->SetWorldSize(BaseWorldSize * Scale);
	OutlineText->SetWorldSize((BaseWorldSize + 3.0f) * Scale);

	FColor FillColor = DamageDigitColor;
	FillColor.A = AlphaByte;
	FillText->SetTextRenderColor(FillColor);

	FColor OutlineColor = DamageOutlineColor;
	OutlineColor.A = AlphaByte;
	OutlineText->SetTextRenderColor(OutlineColor);

	if (Badge)
	{
		Badge->SetRelativeScale3D(FVector(BadgeWorldSize * Scale / 100.0f));
	}

	if (BadgeMaterial)
	{
		FLinearColor BadgeTint = FLinearColor::FromSRGBColor(DamageBadgeColor);
		BadgeTint.A = FadeAlpha;
		BadgeMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), BadgeTint);
	}

	AddActorWorldOffset((FVector(0.0f, 0.0f, RiseSpeed) + Drift) * DeltaSeconds);

	// Keep the number facing the camera.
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
