#include "Effects/ElectroRingActor.h"

#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	UTexture2D* GetRingWhiteTexture()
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

	UMaterialInterface* GetRingBaseMaterial()
	{
		static TStrongObjectPtr<UMaterialInterface> BaseMaterial;
		if (!BaseMaterial.IsValid())
		{
			BaseMaterial.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent")));
		}
		return BaseMaterial.Get();
	}
}

AElectroRingActor::AElectroRingActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	RingMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("RingMesh"));
	SetRootComponent(RingMesh);
	RingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RingMesh->SetGenerateOverlapEvents(false);
	RingMesh->SetCastShadow(false);
	RingMesh->bUseAsyncCooking = false;
	RingMesh->SetTranslucentSortPriority(60);

	InitialLifeSpan = 0.0f;
}

void AElectroRingActor::Init(float InRadius, float InLifeTime, bool bInExpand, const FLinearColor& InColor)
{
	Radius = FMath::Max(10.0f, InRadius);
	LifeTime = FMath::Max(0.05f, InLifeTime);
	bExpand = bInExpand;
	bPulse = !bInExpand;
	Color = InColor;
	Age = 0.0f;

	BuildRing();

	if (UMaterialInterface* BaseMaterial = GetRingBaseMaterial())
	{
		RingMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (RingMaterial)
		{
			RingMaterial->SetTextureParameterValue(TEXT("SlateUI"), GetRingWhiteTexture());
			RingMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			RingMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Color);
			RingMesh->SetMaterial(0, RingMaterial);
		}
	}

	const float StartScale = bExpand ? 0.25f : 1.0f;
	RingMesh->SetRelativeScale3D(FVector(Radius * StartScale));
}

void AElectroRingActor::BuildRing()
{
	if (!RingMesh)
	{
		return;
	}

	const int32 Segments = 72;
	const float InnerRadius = 0.975f;

	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
	TArray<FProcMeshTangent> Tangents;

	Vertices.Reserve(Segments * 2);
	for (int32 Index = 0; Index <= Segments; ++Index)
	{
		const float Angle = 2.0f * PI * Index / Segments;
		const float CosA = FMath::Cos(Angle);
		const float SinA = FMath::Sin(Angle);
		Vertices.Add(FVector(CosA * InnerRadius, SinA * InnerRadius, 0.0f));
		Vertices.Add(FVector(CosA, SinA, 0.0f));
		Normals.Add(FVector::UpVector);
		Normals.Add(FVector::UpVector);
		UVs.Add(FVector2D(0.0f, 0.0f));
		UVs.Add(FVector2D(1.0f, 1.0f));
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
		// Back side so the ring is visible from below too.
		Triangles.Add(A); Triangles.Add(C); Triangles.Add(B);
		Triangles.Add(B); Triangles.Add(C); Triangles.Add(D);
	}

	RingMesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, false);
}

void AElectroRingActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;

	const float Alpha = FMath::Clamp(1.0f - Age / FMath::Max(0.01f, LifeTime), 0.0f, 1.0f);

	float Scale = 1.0f;
	if (bExpand)
	{
		const float AlphaIn = FMath::Clamp(Age / FMath::Max(0.01f, LifeTime), 0.0f, 1.0f);
		Scale = FMath::Lerp(0.25f, 1.0f, AlphaIn);
	}
	else if (bPulse)
	{
		Scale = 1.0f + FMath::Sin(Age * 6.0f) * 0.02f;
	}

	RingMesh->SetRelativeScale3D(FVector(Radius * Scale));

	if (RingMaterial)
	{
		FLinearColor Tint = Color;
		Tint.A *= Alpha;
		RingMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Tint);
	}

	if (Age >= LifeTime)
	{
		Destroy();
	}
}
