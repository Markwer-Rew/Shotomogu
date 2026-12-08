#include "Effects/GrenadeExplosionActor.h"

#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	const FLinearColor CoreColor(10.0f, 6.5f, 2.6f, 1.0f);
	const FLinearColor ShellColor(7.5f, 1.8f, 0.18f, 0.85f);

	UTexture2D* GetExplosionWhiteTexture()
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

	UMaterialInterface* GetExplosionBaseMaterial()
	{
		static TStrongObjectPtr<UMaterialInterface> BaseMaterial;
		if (!BaseMaterial.IsValid())
		{
			BaseMaterial.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent")));
		}
		return BaseMaterial.Get();
	}
}

AGrenadeExplosionActor::AGrenadeExplosionActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	Mesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("BlastMesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCastShadow(false);
	Mesh->bUseAsyncCooking = false;
	Mesh->SetTranslucentSortPriority(80);

	InitialLifeSpan = 0.0f;
}

void AGrenadeExplosionActor::BuildSphere(UProceduralMeshComponent* TargetMesh, int32 Section, float SphereRadius)
{
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
	TArray<FProcMeshTangent> Tangents;

	const int32 Rings = 14;
	const int32 Segments = 24;

	for (int32 Ring = 0; Ring <= Rings; ++Ring)
	{
		const float V = static_cast<float>(Ring) / Rings;
		const float Phi = PI * V;
		const float SinPhi = FMath::Sin(Phi);
		const float CosPhi = FMath::Cos(Phi);

		for (int32 Segment = 0; Segment <= Segments; ++Segment)
		{
			const float U = static_cast<float>(Segment) / Segments;
			const float Theta = 2.0f * PI * U;

			const FVector Normal(SinPhi * FMath::Cos(Theta), SinPhi * FMath::Sin(Theta), CosPhi);
			Vertices.Add(Normal * SphereRadius);
			Normals.Add(Normal);
			UVs.Add(FVector2D(U, V));
			Colors.Add(FLinearColor::White);
			Tangents.Add(FProcMeshTangent(FVector::ForwardVector, false));
		}
	}

	for (int32 Ring = 0; Ring < Rings; ++Ring)
	{
		for (int32 Segment = 0; Segment < Segments; ++Segment)
		{
			const int32 A = Ring * (Segments + 1) + Segment;
			const int32 B = A + (Segments + 1);
			Triangles.Add(A + 0); Triangles.Add(B + 0); Triangles.Add(A + 1);
			Triangles.Add(A + 1); Triangles.Add(B + 0); Triangles.Add(B + 1);
			Triangles.Add(A + 0); Triangles.Add(A + 1); Triangles.Add(B + 0);
			Triangles.Add(A + 1); Triangles.Add(B + 1); Triangles.Add(B + 0);
		}
	}

	TargetMesh->CreateMeshSection_LinearColor(Section, Vertices, Triangles, Normals, UVs, Colors, Tangents, false);
}

void AGrenadeExplosionActor::Init(float InRadius, float InLifeTime)
{
	Radius = FMath::Max(50.0f, InRadius);
	LifeTime = FMath::Max(0.1f, InLifeTime);
	Age = 0.0f;

	BuildSphere(Mesh, 0, 0.45f);
	BuildSphere(Mesh, 1, 1.0f);

	if (UMaterialInterface* BaseMaterial = GetExplosionBaseMaterial())
	{
		CoreMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		OuterMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		UTexture2D* White = GetExplosionWhiteTexture();

		if (CoreMaterial)
		{
			CoreMaterial->SetTextureParameterValue(TEXT("SlateUI"), White);
			CoreMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			CoreMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), CoreColor);
			Mesh->SetMaterial(0, CoreMaterial);
		}
		if (OuterMaterial)
		{
			OuterMaterial->SetTextureParameterValue(TEXT("SlateUI"), White);
			OuterMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			OuterMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), ShellColor);
			Mesh->SetMaterial(1, OuterMaterial);
		}
	}

	SetActorScale3D(FVector(Radius * 0.25f));
}

void AGrenadeExplosionActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Age += DeltaSeconds;
	const float Alpha = FMath::Clamp(Age / LifeTime, 0.0f, 1.0f);
	const float Eased = 1.0f - FMath::Pow(1.0f - Alpha, 2.2f);

	SetActorScale3D(FVector(Radius * (0.25f + 0.85f * Eased)));

	const float Fade = FMath::Pow(1.0f - Alpha, 1.6f);
	if (CoreMaterial)
	{
		FLinearColor Tint = CoreColor;
		Tint.A = Fade;
		CoreMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Tint);
	}
	if (OuterMaterial)
	{
		FLinearColor Tint = ShellColor;
		Tint.A = 0.85f * Fade;
		OuterMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Tint);
	}

	if (Age >= LifeTime)
	{
		Destroy();
	}
}
