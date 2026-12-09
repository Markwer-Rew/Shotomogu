#include "Effects/TurretAlertIcon.h"

#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	UTexture2D* GetAlertWhiteTexture()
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

	UMaterialInterface* GetAlertBaseMaterial()
	{
		static TStrongObjectPtr<UMaterialInterface> BaseMaterial;
		if (!BaseMaterial.IsValid())
		{
			BaseMaterial.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_AlertIcon.M_AlertIcon")));
			if (!BaseMaterial.IsValid())
			{
				BaseMaterial.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent")));
			}
		}
		return BaseMaterial.Get();
	}
}

ATurretAlertIcon::ATurretAlertIcon()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("AlertMesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCastShadow(false);
	Mesh->bUseAsyncCooking = false;
	Mesh->SetTranslucentSortPriority(95);

	InitialLifeSpan = 0.0f;
	SetActorHiddenInGame(true);
}

void ATurretAlertIcon::BeginPlay()
{
	Super::BeginPlay();
	BuildIcon();
}

void ATurretAlertIcon::SetIconColor(const FLinearColor& InColor)
{
	IconColor = InColor;
	if (Material)
	{
		Material->SetVectorParameterValue(TEXT("Color"), IconColor);
		Material->SetVectorParameterValue(TEXT("TintColorAndOpacity"), IconColor);
	}
}

void ATurretAlertIcon::BuildIcon()
{
	if (bBuilt || !Mesh)
	{
		return;
	}
	bBuilt = true;

	// Local plane: X = normal, Y = horizontal, Z = vertical. Icon height = 1.
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
	TArray<FProcMeshTangent> Tangents;

	const auto AddRect = [&](float CenterZ, float Width, float Height)
	{
		const float HalfW = Width * 0.5f;
		const float HalfH = Height * 0.5f;
		const int32 Base = Vertices.Num();
		Vertices.Add(FVector(0.0f, -HalfW, CenterZ - HalfH));
		Vertices.Add(FVector(0.0f, HalfW, CenterZ - HalfH));
		Vertices.Add(FVector(0.0f, HalfW, CenterZ + HalfH));
		Vertices.Add(FVector(0.0f, -HalfW, CenterZ + HalfH));
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Normals.Add(FVector::ForwardVector);
			UVs.Add(FVector2D(0.5f, 0.5f));
			Colors.Add(FLinearColor::White);
			Tangents.Add(FProcMeshTangent(FVector::RightVector, false));
		}
		Triangles.Add(Base + 0); Triangles.Add(Base + 1); Triangles.Add(Base + 2);
		Triangles.Add(Base + 0); Triangles.Add(Base + 2); Triangles.Add(Base + 3);
		Triangles.Add(Base + 0); Triangles.Add(Base + 2); Triangles.Add(Base + 1);
		Triangles.Add(Base + 0); Triangles.Add(Base + 3); Triangles.Add(Base + 2);
	};

	// Bar + dot of an exclamation mark.
	AddRect(0.18f, 0.16f, 0.52f);
	AddRect(-0.30f, 0.16f, 0.16f);

	Mesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, false);

	if (UMaterialInterface* BaseMaterial = GetAlertBaseMaterial())
	{
		Material = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (Material)
		{
			Material->SetTextureParameterValue(TEXT("SlateUI"), GetAlertWhiteTexture());
			Material->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			Material->SetScalarParameterValue(TEXT("Opacity"), 1.0f);
			Material->SetVectorParameterValue(TEXT("Color"), IconColor);
			Material->SetVectorParameterValue(TEXT("TintColorAndOpacity"), IconColor);
			Mesh->SetMaterial(0, Material);
		}
	}
}

