#include "Effects/GrenadeArcPreviewActor.h"

#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	UTexture2D* GetPreviewWhiteTexture()
	{
		static TStrongObjectPtr<UTexture2D> WhiteTexture;
		if (!WhiteTexture.IsValid())
		{
			const int32 Size = 8;
			UTexture2D* Texture = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8);
			if (Texture)
			{
				Texture->SRGB = true;
				Texture->Filter = TF_Bilinear;
				Texture->NeverStream = true;
				FTexture2DMipMap& Mip = Texture->GetPlatformData()->Mips[0];
				FColor* Pixels = static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
				for (int32 Y = 0; Y < Size; ++Y)
				{
					for (int32 X = 0; X < Size; ++X)
					{
						const float U = static_cast<float>(X) / (Size - 1);
						const float V = static_cast<float>(Y) / (Size - 1);
						const float DX = 2.0f * U - 1.0f;
						const float DY = 2.0f * V - 1.0f;
						const float Dist = FMath::Sqrt(DX * DX + DY * DY);
						const float Alpha = FMath::Clamp(1.0f - Dist, 0.0f, 1.0f);
						Pixels[Y * Size + X] = FColor(255, 255, 255, static_cast<uint8>(Alpha * 255.0f));
					}
				}
				Mip.BulkData.Unlock();
				Texture->UpdateResource();
			}
			WhiteTexture.Reset(Texture);
		}
		return WhiteTexture.Get();
	}

	UMaterialInterface* GetPreviewBaseMaterial()
	{
		static TStrongObjectPtr<UMaterialInterface> BaseMaterial;
		if (!BaseMaterial.IsValid())
		{
			BaseMaterial.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent")));
		}
		return BaseMaterial.Get();
	}
}

AGrenadeArcPreviewActor::AGrenadeArcPreviewActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("ArcMesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCastShadow(false);
	Mesh->bUseAsyncCooking = false;
	Mesh->SetTranslucentSortPriority(60);

	InitialLifeSpan = 0.0f;
}

void AGrenadeArcPreviewActor::SetArcTint(const FLinearColor& InTint)
{
	ArcTint = InTint;
	if (Material)
	{
		Material->SetVectorParameterValue(TEXT("TintColorAndOpacity"), ArcTint);
	}
}

void AGrenadeArcPreviewActor::UpdateArc(const TArray<FVector>& Points, const FVector& ViewLocation)
{
	if (Points.Num() < 2)
	{
		return;
	}

	if (!Material)
	{
		if (UMaterialInterface* BaseMaterial = GetPreviewBaseMaterial())
		{
			Material = UMaterialInstanceDynamic::Create(BaseMaterial, this);
			if (Material)
			{
				Material->SetTextureParameterValue(TEXT("SlateUI"), GetPreviewWhiteTexture());
				Material->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
				Material->SetVectorParameterValue(TEXT("TintColorAndOpacity"), ArcTint);
			}
		}
	}

	BuildMesh(Points, ViewLocation);
	if (Material)
	{
		Mesh->SetMaterial(0, Material);
	}
}

void AGrenadeArcPreviewActor::BuildMesh(const TArray<FVector>& Points, const FVector& ViewLocation)
{
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
	TArray<FProcMeshTangent> Tangents;

	const FVector LocalOrigin = GetActorLocation();
	const int32 PointCount = Points.Num();

	// Continuous camera-facing ribbon so the arc reads as a clear line.
	for (int32 Index = 0; Index < PointCount - 1; ++Index)
	{
		const FVector SegmentStart = Points[Index] - LocalOrigin;
		const FVector SegmentEnd = Points[Index + 1] - LocalOrigin;
		FVector ToView = ViewLocation - (Points[Index] + LocalOrigin);
		ToView.Z = 0.0f;
		FVector Side = FVector::CrossProduct((SegmentEnd - SegmentStart).GetSafeNormal(), ToView.GetSafeNormal()).GetSafeNormal();
		if (Side.IsNearlyZero())
		{
			Side = FVector::RightVector;
		}

		const float Width = 3.0f;
		const int32 Base = Vertices.Num();
		Vertices.Add(SegmentStart - Side * Width);
		Vertices.Add(SegmentStart + Side * Width);
		Vertices.Add(SegmentEnd - Side * Width);
		Vertices.Add(SegmentEnd + Side * Width);

		const FVector Normal = ToView.GetSafeNormal();
		for (int32 Vertex = 0; Vertex < 4; ++Vertex)
		{
			Normals.Add(Normal);
			UVs.Add(FVector2D(0.5f, 0.5f));
			Colors.Add(FLinearColor::White);
			Tangents.Add(FProcMeshTangent(Side, false));
		}

		Triangles.Add(Base + 0); Triangles.Add(Base + 1); Triangles.Add(Base + 2);
		Triangles.Add(Base + 1); Triangles.Add(Base + 3); Triangles.Add(Base + 2);
		Triangles.Add(Base + 0); Triangles.Add(Base + 2); Triangles.Add(Base + 1);
		Triangles.Add(Base + 1); Triangles.Add(Base + 2); Triangles.Add(Base + 3);
	}

	for (int32 Index = 0; Index < PointCount; ++Index)
	{
		const FVector Center = Points[Index] - LocalOrigin;
		FVector ToView = ViewLocation - (Center + LocalOrigin);
		ToView.Z = 0.0f;
		FVector Side = FVector::CrossProduct(ToView.GetSafeNormal(), FVector::UpVector).GetSafeNormal();
		if (Side.IsNearlyZero())
		{
			Side = FVector::RightVector;
		}
		const FVector Up = FVector::UpVector;

		// Dots get slightly bigger towards the end of the arc.
		const float Size = FMath::Lerp(6.0f, 12.0f, static_cast<float>(Index) / (PointCount - 1));

		const int32 Base = Vertices.Num();
		Vertices.Add(Center - Side * Size - Up * Size);
		Vertices.Add(Center + Side * Size - Up * Size);
		Vertices.Add(Center + Side * Size + Up * Size);
		Vertices.Add(Center - Side * Size + Up * Size);

		Normals.Add(ToView.GetSafeNormal());
		Normals.Add(ToView.GetSafeNormal());
		Normals.Add(ToView.GetSafeNormal());
		Normals.Add(ToView.GetSafeNormal());

		UVs.Add(FVector2D(0.0f, 0.0f));
		UVs.Add(FVector2D(1.0f, 0.0f));
		UVs.Add(FVector2D(1.0f, 1.0f));
		UVs.Add(FVector2D(0.0f, 1.0f));

		Colors.Add(FLinearColor::White);
		Colors.Add(FLinearColor::White);
		Colors.Add(FLinearColor::White);
		Colors.Add(FLinearColor::White);

		Tangents.Add(FProcMeshTangent(Side, false));
		Tangents.Add(FProcMeshTangent(Side, false));
		Tangents.Add(FProcMeshTangent(Side, false));
		Tangents.Add(FProcMeshTangent(Side, false));

		Triangles.Add(Base + 0); Triangles.Add(Base + 1); Triangles.Add(Base + 2);
		Triangles.Add(Base + 0); Triangles.Add(Base + 2); Triangles.Add(Base + 3);
		Triangles.Add(Base + 0); Triangles.Add(Base + 2); Triangles.Add(Base + 1);
		Triangles.Add(Base + 0); Triangles.Add(Base + 3); Triangles.Add(Base + 2);
	}

	// Landing ring.
	const FVector Landing = Points.Last() + FVector(0.0f, 0.0f, 3.0f) - LocalOrigin;
	const int32 RingSegments = 24;
	const float OuterRadius = 65.0f;
	const float InnerRadius = 52.0f;
	const int32 RingStart = Vertices.Num();
	for (int32 Index = 0; Index <= RingSegments; ++Index)
	{
		const float Angle = (2.0f * PI * Index) / RingSegments;
		const FVector Dir(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f);
		Vertices.Add(Landing + Dir * OuterRadius);
		Vertices.Add(Landing + Dir * InnerRadius);
		Normals.Add(FVector::UpVector);
		Normals.Add(FVector::UpVector);
		UVs.Add(FVector2D(0.5f, 0.5f));
		UVs.Add(FVector2D(0.5f, 0.5f));
		Colors.Add(FLinearColor::White);
		Colors.Add(FLinearColor::White);
		Tangents.Add(FProcMeshTangent(FVector::RightVector, false));
		Tangents.Add(FProcMeshTangent(FVector::RightVector, false));
	}
	for (int32 Index = 0; Index < RingSegments; ++Index)
	{
		const int32 A = RingStart + Index * 2;
		Triangles.Add(A + 0); Triangles.Add(A + 1); Triangles.Add(A + 2);
		Triangles.Add(A + 1); Triangles.Add(A + 3); Triangles.Add(A + 2);
		Triangles.Add(A + 0); Triangles.Add(A + 2); Triangles.Add(A + 1);
		Triangles.Add(A + 1); Triangles.Add(A + 2); Triangles.Add(A + 3);
	}

	Mesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, false);
}
