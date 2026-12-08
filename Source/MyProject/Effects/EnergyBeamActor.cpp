#include "Effects/EnergyBeamActor.h"

#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	const FLinearColor BeamCoreColor(4.0f, 7.5f, 10.0f, 1.0f);
	const FLinearColor BeamHaloColor(0.25f, 2.4f, 6.0f, 0.55f);

	UTexture2D* GetBeamGradientTexture()
	{
		static TStrongObjectPtr<UTexture2D> GradientTexture;
		if (!GradientTexture.IsValid())
		{
			const int32 Width = 64;
			const int32 Height = 8;
			UTexture2D* Texture = UTexture2D::CreateTransient(Width, Height, PF_B8G8R8A8);
			if (Texture)
			{
				Texture->SRGB = true;
				Texture->Filter = TF_Bilinear;
				Texture->NeverStream = true;
				FTexture2DMipMap& Mip = Texture->GetPlatformData()->Mips[0];
				FColor* Pixels = static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
				for (int32 Y = 0; Y < Height; ++Y)
				{
					for (int32 X = 0; X < Width; ++X)
					{
						const float U = static_cast<float>(X) / (Width - 1);
						const float Edge = 1.0f - FMath::Abs(2.0f * U - 1.0f);
						const float Plateau = FMath::Clamp((Edge - 0.3f) / 0.7f, 0.0f, 1.0f);
						const float Alpha = FMath::Pow(Plateau, 0.8f);
						Pixels[Y * Width + X] = FColor(255, 255, 255, static_cast<uint8>(Alpha * 255.0f));
					}
				}
				Mip.BulkData.Unlock();
				Texture->UpdateResource();
			}
			GradientTexture.Reset(Texture);
		}
		return GradientTexture.Get();
	}

	UMaterialInterface* GetEnergyBeamBaseMaterial()
	{
		static TStrongObjectPtr<UMaterialInterface> BaseMaterial;
		if (!BaseMaterial.IsValid())
		{
			BaseMaterial.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent")));
		}
		return BaseMaterial.Get();
	}
}

AEnergyBeamActor::AEnergyBeamActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	BeamMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("BeamMesh"));
	SetRootComponent(BeamMesh);
	BeamMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeamMesh->SetGenerateOverlapEvents(false);
	BeamMesh->SetCastShadow(false);
	BeamMesh->bUseAsyncCooking = false;
	BeamMesh->SetTranslucentSortPriority(70);

	InitialLifeSpan = 0.0f;
}

void AEnergyBeamActor::Init(const FVector& InStart, const FVector& InDirection, float InLength)
{
	StartPoint = InStart;
	SetActorLocation(InStart);

	BeamDirection = InDirection.GetSafeNormal();
	if (BeamDirection.IsNearlyZero())
	{
		BeamDirection = GetActorForwardVector();
	}
	SetActorRotation(BeamDirection.Rotation());

	BeamLength = FMath::Max(100.0f, InLength);
	Age = 0.0f;

	UMaterialInterface* BaseMaterial = GetEnergyBeamBaseMaterial();
	if (BaseMaterial)
	{
		CoreMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		HaloMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		UTexture2D* Gradient = GetBeamGradientTexture();

		if (CoreMaterial)
		{
			CoreMaterial->SetTextureParameterValue(TEXT("SlateUI"), Gradient);
			CoreMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			CoreMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), BeamCoreColor);
		}
		if (HaloMaterial)
		{
			HaloMaterial->SetTextureParameterValue(TEXT("SlateUI"), Gradient);
			HaloMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			HaloMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), BeamHaloColor);
		}
	}

	Rebuild();
	if (CoreMaterial) { BeamMesh->SetMaterial(0, CoreMaterial); }
	if (HaloMaterial) { BeamMesh->SetMaterial(1, HaloMaterial); }
}

void AEnergyBeamActor::Rebuild()
{
	if (!BeamMesh)
	{
		return;
	}

	// Geometry is built along the actor local +X; the actor rotation aims the beam.
	const FVector Dir = FVector::ForwardVector;
	const FVector Side = FVector::RightVector;
	const FVector Up = FVector::UpVector;

	const int32 Segments = 18;

	const auto BuildLayer = [&](int32 Section, float BaseWidth, const FLinearColor&, float WobbleScale)
	{
		TArray<FVector> Vertices;
		TArray<int32> Triangles;
		TArray<FVector> Normals;
		TArray<FVector2D> UVs;
		TArray<FLinearColor> Colors;
		TArray<FProcMeshTangent> Tangents;

		for (int32 Index = 0; Index <= Segments; ++Index)
		{
			const float T = static_cast<float>(Index) / Segments;
			const float Taper = FMath::Sin(FMath::Clamp(T, 0.02f, 0.98f) * PI);
			const float Width = BaseWidth * (0.45f + 0.75f * Taper);
			const float WobbleSide = FMath::Sin(T * 9.0f + Age * 22.0f) * WobbleScale * Taper;
			const float WobbleUp = FMath::Cos(T * 7.0f - Age * 18.0f) * WobbleScale * Taper;
			const FVector Center = Dir * (BeamLength * T) + Side * WobbleSide + Up * WobbleUp;

			const FVector HalfSide = Side * Width;
			const FVector HalfUp = Up * Width;

			// First plane (side).
			Vertices.Add(Center - HalfSide);
			Vertices.Add(Center + HalfSide);
			// Second plane (up).
			Vertices.Add(Center - HalfUp);
			Vertices.Add(Center + HalfUp);

			for (int32 Vertex = 0; Vertex < 4; ++Vertex)
			{
				Normals.Add(Up);
				Colors.Add(FLinearColor::White);
				Tangents.Add(FProcMeshTangent(Side, false));
			}
			UVs.Add(FVector2D(0.0f, T));
			UVs.Add(FVector2D(1.0f, T));
			UVs.Add(FVector2D(0.0f, T));
			UVs.Add(FVector2D(1.0f, T));
		}

		for (int32 Index = 0; Index < Segments; ++Index)
		{
			const int32 A = Index * 4;
			const int32 B = A + 4;
			// Plane 1.
			Triangles.Add(A + 0); Triangles.Add(A + 1); Triangles.Add(B + 0);
			Triangles.Add(A + 1); Triangles.Add(B + 1); Triangles.Add(B + 0);
			Triangles.Add(A + 0); Triangles.Add(B + 0); Triangles.Add(A + 1);
			Triangles.Add(A + 1); Triangles.Add(B + 0); Triangles.Add(B + 1);
			// Plane 2.
			Triangles.Add(A + 2); Triangles.Add(A + 3); Triangles.Add(B + 2);
			Triangles.Add(A + 3); Triangles.Add(B + 3); Triangles.Add(B + 2);
			Triangles.Add(A + 2); Triangles.Add(B + 2); Triangles.Add(A + 3);
			Triangles.Add(A + 3); Triangles.Add(B + 2); Triangles.Add(B + 3);
		}

		BeamMesh->CreateMeshSection_LinearColor(Section, Vertices, Triangles, Normals, UVs, Colors, Tangents, false);
	};

	BuildLayer(0, 30.0f, BeamCoreColor, 3.0f);
	BuildLayer(1, 85.0f, FLinearColor(1.2f, 4.0f, 8.0f, 0.9f), 6.0f);
	BuildLayer(2, 185.0f, BeamHaloColor, 12.0f);

	if (CoreMaterial) { BeamMesh->SetMaterial(0, CoreMaterial); }
	if (HaloMaterial) { BeamMesh->SetMaterial(1, HaloMaterial); BeamMesh->SetMaterial(2, HaloMaterial); }
}

void AEnergyBeamActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;

	Rebuild();

	const float Alpha = FMath::Clamp(1.0f - Age / FMath::Max(0.01f, LifeTime), 0.0f, 1.0f);
	if (CoreMaterial)
	{
		FLinearColor Tint = BeamCoreColor;
		Tint.A = Alpha;
		CoreMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Tint);
	}
	if (HaloMaterial)
	{
		FLinearColor Tint = BeamHaloColor;
		Tint.A = 0.5f * Alpha;
		HaloMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Tint);
	}

	if (Age >= LifeTime)
	{
		Destroy();
	}
}
