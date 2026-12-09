#include "Effects/EmiConeActor.h"

#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	const FLinearColor EmiColor(0.3f, 3.5f, 6.0f, 0.55f);

	UTexture2D* GetEmiWhiteTexture()
	{
		static TStrongObjectPtr<UTexture2D> WhiteTexture;
		if (!WhiteTexture.IsValid())
		{
			const int32 Size = 4;
			UTexture2D* Texture = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8);
			if (Texture)
			{
				Texture->SRGB = true;
				Texture->NeverStream = true;
				FTexture2DMipMap& Mip = Texture->GetPlatformData()->Mips[0];
				FColor* Pixels = static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
				for (int32 Index = 0; Index < Size * Size; ++Index)
				{
					Pixels[Index] = FColor(255, 255, 255, 255);
				}
				Mip.BulkData.Unlock();
				Texture->UpdateResource();
			}
			WhiteTexture.Reset(Texture);
		}
		return WhiteTexture.Get();
	}

	UMaterialInterface* GetEmiBaseMaterial()
	{
		static TStrongObjectPtr<UMaterialInterface> BaseMaterial;
		if (!BaseMaterial.IsValid())
		{
			BaseMaterial.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent")));
		}
		return BaseMaterial.Get();
	}
}

AEmiConeActor::AEmiConeActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	ConeMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("ConeMesh"));
	SetRootComponent(ConeMesh);
	ConeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ConeMesh->SetGenerateOverlapEvents(false);
	ConeMesh->SetCastShadow(false);
	ConeMesh->bUseAsyncCooking = false;
	ConeMesh->SetTranslucentSortPriority(55);

	InitialLifeSpan = 0.0f;
}

void AEmiConeActor::Init(float InRadius, float InHalfAngleDegrees)
{
	Radius = FMath::Max(100.0f, InRadius);
	HalfAngle = FMath::Clamp(InHalfAngleDegrees, 5.0f, 85.0f);
	Age = 0.0f;

	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
	TArray<FProcMeshTangent> Tangents;

	const int32 Segments = 32;
	Vertices.Add(FVector::ZeroVector);
	Normals.Add(FVector::UpVector);
	UVs.Add(FVector2D::ZeroVector);
	Colors.Add(FLinearColor::White);
	Tangents.Add(FProcMeshTangent(FVector::ForwardVector, false));

	const float HalfAngleRad = FMath::DegreesToRadians(HalfAngle);
	for (int32 Index = 0; Index <= Segments; ++Index)
	{
		const float Alpha = static_cast<float>(Index) / Segments;
		const float Angle = FMath::Lerp(-HalfAngleRad, HalfAngleRad, Alpha);
		Vertices.Add(FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f) * Radius);
		Normals.Add(FVector::UpVector);
		UVs.Add(FVector2D(0.0f, Alpha));
		Colors.Add(FLinearColor::White);
		Tangents.Add(FProcMeshTangent(FVector::ForwardVector, false));
	}

	for (int32 Index = 1; Index <= Segments; ++Index)
	{
		Triangles.Add(0);
		Triangles.Add(Index);
		Triangles.Add(Index + 1);
		Triangles.Add(0);
		Triangles.Add(Index + 1);
		Triangles.Add(Index);
	}

	ConeMesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, false);

	if (UMaterialInterface* BaseMaterial = GetEmiBaseMaterial())
	{
		ConeMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (ConeMaterial)
		{
			ConeMaterial->SetTextureParameterValue(TEXT("SlateUI"), GetEmiWhiteTexture());
			ConeMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			ConeMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), EmiColor);
			ConeMesh->SetMaterial(0, ConeMaterial);
		}
	}

	SetActorLocation(GetActorLocation() - FVector(0.0f, 0.0f, 8.0f));
}

void AEmiConeActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;

	if (ConeMaterial)
	{
		const float Pulse = 0.7f + 0.3f * FMath::Sin(Age * 7.0f);
		FLinearColor Tint = EmiColor;
		Tint.A = 0.55f * Pulse;
		ConeMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Tint);
	}
}
