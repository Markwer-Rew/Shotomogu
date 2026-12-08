#include "Effects/TeleportArrowActor.h"

#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	const FLinearColor TeleportColor(1.4f, 0.5f, 6.0f, 0.9f);

	UTexture2D* GetTeleportWhiteTexture()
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

	UMaterialInterface* GetTeleportBaseMaterial()
	{
		static TStrongObjectPtr<UMaterialInterface> BaseMaterial;
		if (!BaseMaterial.IsValid())
		{
			BaseMaterial.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent")));
		}
		return BaseMaterial.Get();
	}
}

ATeleportArrowActor::ATeleportArrowActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	MarkerMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("MarkerMesh"));
	SetRootComponent(MarkerMesh);
	MarkerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MarkerMesh->SetGenerateOverlapEvents(false);
	MarkerMesh->SetCastShadow(false);
	MarkerMesh->bUseAsyncCooking = false;
	MarkerMesh->SetTranslucentSortPriority(60);

	InitialLifeSpan = 0.0f;
}

void ATeleportArrowActor::Init()
{
	BuildMarker();

	if (UMaterialInterface* BaseMaterial = GetTeleportBaseMaterial())
	{
		MarkerMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (MarkerMaterial)
		{
			MarkerMaterial->SetTextureParameterValue(TEXT("SlateUI"), GetTeleportWhiteTexture());
			MarkerMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			MarkerMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), TeleportColor);
			MarkerMesh->SetMaterial(0, MarkerMaterial);
		}
	}
}

void ATeleportArrowActor::BuildMarker()
{
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
	TArray<FProcMeshTangent> Tangents;

	const auto AddQuad = [&](const FVector& A, const FVector& B, const FVector& C, const FVector& D)
	{
		const int32 Base = Vertices.Num();
		Vertices.Add(A);
		Vertices.Add(B);
		Vertices.Add(C);
		Vertices.Add(D);
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Normals.Add(FVector::UpVector);
			UVs.Add(FVector2D::ZeroVector);
			Colors.Add(FLinearColor::White);
			Tangents.Add(FProcMeshTangent(FVector::ForwardVector, false));
		}
		Triangles.Add(Base + 0); Triangles.Add(Base + 1); Triangles.Add(Base + 2);
		Triangles.Add(Base + 1); Triangles.Add(Base + 3); Triangles.Add(Base + 2);
		Triangles.Add(Base + 0); Triangles.Add(Base + 2); Triangles.Add(Base + 1);
		Triangles.Add(Base + 1); Triangles.Add(Base + 2); Triangles.Add(Base + 3);
	};

	const auto AddTriangle = [&](const FVector& A, const FVector& B, const FVector& C)
	{
		const int32 Base = Vertices.Num();
		Vertices.Add(A);
		Vertices.Add(B);
		Vertices.Add(C);
		for (int32 Index = 0; Index < 3; ++Index)
		{
			Normals.Add(FVector::UpVector);
			UVs.Add(FVector2D::ZeroVector);
			Colors.Add(FLinearColor::White);
			Tangents.Add(FProcMeshTangent(FVector::ForwardVector, false));
		}
		Triangles.Add(Base + 0); Triangles.Add(Base + 1); Triangles.Add(Base + 2);
		Triangles.Add(Base + 0); Triangles.Add(Base + 2); Triangles.Add(Base + 1);
	};

	// Ground ring.
	const int32 Segments = 48;
	for (int32 Index = 0; Index <= Segments; ++Index)
	{
		const float Angle = 2.0f * PI * Index / Segments;
		const float CosA = FMath::Cos(Angle);
		const float SinA = FMath::Sin(Angle);
		Vertices.Add(FVector(CosA * 52.0f, SinA * 52.0f, 2.0f));
		Vertices.Add(FVector(CosA * 62.0f, SinA * 62.0f, 2.0f));
		Normals.Add(FVector::UpVector);
		Normals.Add(FVector::UpVector);
		UVs.Add(FVector2D::ZeroVector);
		UVs.Add(FVector2D::UnitVector);
		Colors.Add(FLinearColor::White);
		Colors.Add(FLinearColor::White);
		Tangents.Add(FProcMeshTangent(FVector::ForwardVector, false));
		Tangents.Add(FProcMeshTangent(FVector::ForwardVector, false));
	}
	for (int32 Index = 0; Index < Segments; ++Index)
	{
		const int32 A = Index * 2;
		const int32 B = A + 1;
		const int32 C = A + 2;
		const int32 D = A + 3;
		Triangles.Add(A); Triangles.Add(B); Triangles.Add(C);
		Triangles.Add(B); Triangles.Add(D); Triangles.Add(C);
		Triangles.Add(A); Triangles.Add(C); Triangles.Add(B);
		Triangles.Add(B); Triangles.Add(C); Triangles.Add(D);
	}

	// Arrow shaft (two crossed quads) and head (two crossed triangles pointing down).
	const float ShaftWidth = 4.0f;
	const float HeadWidth = 20.0f;
	const float ShaftTop = 165.0f;
	const float ShaftBottom = 65.0f;

	AddQuad(FVector(-ShaftWidth, 0.0f, ShaftBottom), FVector(ShaftWidth, 0.0f, ShaftBottom),
		FVector(-ShaftWidth, 0.0f, ShaftTop), FVector(ShaftWidth, 0.0f, ShaftTop));
	AddQuad(FVector(0.0f, -ShaftWidth, ShaftBottom), FVector(0.0f, ShaftWidth, ShaftBottom),
		FVector(0.0f, -ShaftWidth, ShaftTop), FVector(0.0f, ShaftWidth, ShaftTop));

	AddTriangle(FVector(-HeadWidth, 0.0f, ShaftBottom), FVector(HeadWidth, 0.0f, ShaftBottom), FVector(0.0f, 0.0f, 6.0f));
	AddTriangle(FVector(0.0f, -HeadWidth, ShaftBottom), FVector(0.0f, HeadWidth, ShaftBottom), FVector(0.0f, 0.0f, 6.0f));

	MarkerMesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, false);
}

void ATeleportArrowActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;

	// Slow spin so the marker reads as an indicator.
	AddActorLocalRotation(FRotator(0.0f, 45.0f * DeltaSeconds, 0.0f));

	if (MarkerMaterial)
	{
		const float Pulse = 0.75f + 0.25f * FMath::Sin(Age * 8.0f);
		FLinearColor Tint = TeleportColor;
		Tint.A = 0.9f * Pulse;
		MarkerMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Tint);
	}
}
