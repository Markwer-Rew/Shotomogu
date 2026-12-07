#include "Effects/LightningBeamActor.h"

#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	/** HDR blue glow around the bolt. */
	const FLinearColor OuterTint(0.02f, 0.25f, 2.6f, 0.65f);

	/** Bright blue-white core. */
	const FLinearColor CoreTint(0.9f, 2.6f, 7.0f, 1.0f);

	UMaterialInterface* GetBeamBaseMaterial()
	{
		static TStrongObjectPtr<UMaterialInterface> BaseMaterial;
		if (!BaseMaterial.IsValid())
		{
			BaseMaterial.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent")));
		}
		return BaseMaterial.Get();
	}

	UTexture2D* GetWhiteTexture()
	{
		static TStrongObjectPtr<UTexture2D> WhiteTexture;
		if (!WhiteTexture.IsValid())
		{
			const int32 Size = 4;
			UTexture2D* Texture = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8);
			if (Texture)
			{
				Texture->SRGB = true;
				Texture->Filter = TF_Bilinear;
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
}

ALightningBeamActor::ALightningBeamActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	Mesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("BeamMesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCastShadow(false);
	Mesh->bUseAsyncCooking = false;
	Mesh->SetTranslucentSortPriority(50);

	InitialLifeSpan = 0.0f;
}

void ALightningBeamActor::Init(const FVector& InStart, const FVector& InEnd, const FVector& InViewLocation)
{
	Start = InStart;
	End = InEnd;
	ViewLocation = InViewLocation;

	if (UMaterialInterface* BaseMaterial = GetBeamBaseMaterial())
	{
		OuterMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		CoreMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);

		if (OuterMaterial)
		{
			OuterMaterial->SetTextureParameterValue(TEXT("SlateUI"), GetWhiteTexture());
			OuterMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			OuterMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), OuterTint);
		}
		if (CoreMaterial)
		{
			CoreMaterial->SetTextureParameterValue(TEXT("SlateUI"), GetWhiteTexture());
			CoreMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			CoreMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), CoreTint);
		}
	}

	RebuildMesh();
}

void ALightningBeamActor::RebuildMesh()
{
	if (!Mesh)
	{
		return;
	}

	const FVector ActorLocation = GetActorLocation();
	const FVector LocalStart = Start - ActorLocation;
	const FVector LocalEnd = End - ActorLocation;
	const FVector LocalView = ViewLocation - ActorLocation;

	const int32 PointCount = FMath::Max(3, NumPoints);
	const float Length = FMath::Max(1.0f, FVector::Dist(LocalStart, LocalEnd));
	const float JitterAmount = Length * 0.018f;

	TArray<FVector> Points;
	Points.Reserve(PointCount);
	for (int32 Index = 0; Index < PointCount; ++Index)
	{
		const float Alpha = static_cast<float>(Index) / static_cast<float>(PointCount - 1);
		FVector Point = FMath::Lerp(LocalStart, LocalEnd, Alpha);

		if (Index > 0 && Index < PointCount - 1)
		{
			const FVector Direction = (LocalEnd - LocalStart).GetSafeNormal();
			const FVector ToView = (LocalView - Point).GetSafeNormal();
			FVector Side = FVector::CrossProduct(Direction, ToView).GetSafeNormal();
			if (Side.IsNearlyZero())
			{
				Side = FVector::ForwardVector;
			}
			const FVector Up = FVector::CrossProduct(Side, Direction).GetSafeNormal();
			const float Envelope = FMath::Sin(Alpha * PI);
			const float Jitter = JitterAmount * Envelope;
			Point += Side * FMath::FRandRange(-Jitter, Jitter);
			Point += Up * FMath::FRandRange(-Jitter, Jitter);
		}

		Points.Add(Point);
	}

	const auto BuildRibbon = [this, &Points, LocalView](int32 SectionIndex, float Width, UMaterialInstanceDynamic* Material, bool bSecondAxis)
	{
		TArray<FVector> Vertices;
		TArray<int32> Triangles;
		TArray<FVector> Normals;
		TArray<FVector2D> UVs;
		TArray<FLinearColor> Colors;
		TArray<FProcMeshTangent> Tangents;

		const int32 Count = Points.Num();
		Vertices.Reserve(Count * 2);
		Normals.Reserve(Count * 2);
		UVs.Reserve(Count * 2);
		Colors.Reserve(Count * 2);

		for (int32 Index = 0; Index < Count; ++Index)
		{
			const FVector Previous = Points[FMath::Max(0, Index - 1)];
			const FVector Next = Points[FMath::Min(Count - 1, Index + 1)];
			const FVector Direction = (Next - Previous).GetSafeNormal();
			const FVector ToView = (LocalView - Points[Index]).GetSafeNormal();
			FVector Side = FVector::CrossProduct(Direction, ToView);
			if (Side.SizeSquared() < 1e-4f)
			{
				Side = FVector::CrossProduct(Direction, FVector::UpVector);
			}
			if (Side.SizeSquared() < 1e-4f)
			{
				Side = FVector::CrossProduct(Direction, FVector::RightVector);
			}
			Side = Side.GetSafeNormal();
			if (bSecondAxis)
			{
				Side = FVector::CrossProduct(Direction, Side).GetSafeNormal();
			}
			Side *= Width * 0.5f;

			Vertices.Add(Points[Index] - Side);
			Vertices.Add(Points[Index] + Side);
			Normals.Add(Direction);
			Normals.Add(Direction);
			UVs.Add(FVector2D(0.0f, Index / static_cast<float>(Count - 1)));
			UVs.Add(FVector2D(1.0f, Index / static_cast<float>(Count - 1)));
			Colors.Add(FLinearColor::White);
			Colors.Add(FLinearColor::White);
			Tangents.Add(FProcMeshTangent(Side.GetSafeNormal(), false));
			Tangents.Add(FProcMeshTangent(Side.GetSafeNormal(), false));
		}

		for (int32 Index = 0; Index < Count - 1; ++Index)
		{
			const int32 A = Index * 2;
			const int32 B = A + 1;
			const int32 C = A + 2;
			const int32 D = A + 3;

			Triangles.Add(A);
			Triangles.Add(B);
			Triangles.Add(C);

			Triangles.Add(B);
			Triangles.Add(D);
			Triangles.Add(C);

			// Back side, so the bolt is visible from every angle.
			Triangles.Add(A);
			Triangles.Add(C);
			Triangles.Add(B);

			Triangles.Add(B);
			Triangles.Add(C);
			Triangles.Add(D);
		}

		Mesh->CreateMeshSection_LinearColor(SectionIndex, Vertices, Triangles, Normals, UVs, Colors, Tangents, false);
		if (Material)
		{
			Mesh->SetMaterial(SectionIndex, Material);
		}
	};

	BuildRibbon(0, OuterWidth, OuterMaterial, false);
	BuildRibbon(1, CoreWidth, CoreMaterial, false);
	BuildRibbon(2, OuterWidth, OuterMaterial, true);
	BuildRibbon(3, CoreWidth, CoreMaterial, true);
}

void ALightningBeamActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Age += DeltaSeconds;

	// Re-jitter the bolt while it lives and fade it out at the end.
	RebuildMesh();

	const float FadeAlpha = FMath::Clamp(1.0f - Age / FMath::Max(0.01f, LifeTime), 0.0f, 1.0f);

	if (OuterMaterial)
	{
		FLinearColor Tint = OuterTint;
		Tint.A *= FadeAlpha;
		OuterMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Tint);
	}
	if (CoreMaterial)
	{
		FLinearColor Tint = CoreTint;
		Tint.A *= FadeAlpha;
		CoreMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Tint);
	}

	if (Age >= LifeTime)
	{
		Destroy();
	}
}
