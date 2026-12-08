#include "Effects/DashTrailActor.h"

#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	const FLinearColor DashColor(1.5f, 5.0f, 8.0f, 0.8f);

	UTexture2D* GetDashWhiteTexture()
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

	UMaterialInterface* GetDashBaseMaterial()
	{
		static TStrongObjectPtr<UMaterialInterface> BaseMaterial;
		if (!BaseMaterial.IsValid())
		{
			BaseMaterial.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent")));
		}
		return BaseMaterial.Get();
	}
}

ADashTrailActor::ADashTrailActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	StreakMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("StreakMesh"));
	SetRootComponent(StreakMesh);
	StreakMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	StreakMesh->SetGenerateOverlapEvents(false);
	StreakMesh->SetCastShadow(false);
	StreakMesh->bUseAsyncCooking = false;
	StreakMesh->SetTranslucentSortPriority(45);

	InitialLifeSpan = 0.0f;
}

void ADashTrailActor::Init(const FVector& InDirection, float InLifeTime)
{
	LifeTime = FMath::Max(0.05f, InLifeTime);
	Age = 0.0f;

	FVector Direction = InDirection.GetSafeNormal();
	if (Direction.IsNearlyZero())
	{
		Direction = GetActorForwardVector();
	}
	SetActorRotation(Direction.Rotation());

	BuildStreaks(Direction);

	if (UMaterialInterface* BaseMaterial = GetDashBaseMaterial())
	{
		StreakMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (StreakMaterial)
		{
			StreakMaterial->SetTextureParameterValue(TEXT("SlateUI"), GetDashWhiteTexture());
			StreakMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			StreakMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), DashColor);
			StreakMesh->SetMaterial(0, StreakMaterial);
		}
	}
}

void ADashTrailActor::BuildStreaks(const FVector& Direction)
{
	// Streaks are built in world space around the actor (local space, actor rotation = dash direction).
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
	TArray<FProcMeshTangent> Tangents;

	const int32 StreakCount = 7;
	for (int32 Index = 0; Index < StreakCount; ++Index)
	{
		const float SideOffset = FMath::FRandRange(-70.0f, 70.0f);
		const float HeightOffset = FMath::FRandRange(-40.0f, 90.0f);
		const float Length = FMath::FRandRange(180.0f, 380.0f);
		const float Width = FMath::FRandRange(4.0f, 10.0f);
		const float StartX = FMath::FRandRange(-80.0f, 20.0f);

		const FVector Offset(0.0f, SideOffset, HeightOffset);
		const FVector Top(Offset + FVector(StartX, 0.0f, Width * 0.5f));
		const FVector Bottom(Offset - FVector(0.0f, 0.0f, Width * 0.5f));
		const FVector Tail(Offset - FVector(Length, 0.0f, 0.0f));

		const int32 Base = Vertices.Num();
		Vertices.Add(Top);
		Vertices.Add(Bottom);
		Vertices.Add(Tail + FVector(0.0f, 0.0f, Width * 0.5f));
		Vertices.Add(Tail - FVector(0.0f, 0.0f, Width * 0.5f));

		Normals.Add(FVector::RightVector);
		Normals.Add(FVector::RightVector);
		Normals.Add(FVector::RightVector);
		Normals.Add(FVector::RightVector);
		UVs.Add(FVector2D(0.0f, 0.0f));
		UVs.Add(FVector2D(0.0f, 1.0f));
		UVs.Add(FVector2D(1.0f, 0.0f));
		UVs.Add(FVector2D(1.0f, 1.0f));
		for (int32 Vertex = 0; Vertex < 4; ++Vertex)
		{
			Colors.Add(FLinearColor::White);
			Tangents.Add(FProcMeshTangent(FVector::ForwardVector, false));
		}

		Triangles.Add(Base + 0); Triangles.Add(Base + 1); Triangles.Add(Base + 2);
		Triangles.Add(Base + 1); Triangles.Add(Base + 3); Triangles.Add(Base + 2);
		Triangles.Add(Base + 0); Triangles.Add(Base + 2); Triangles.Add(Base + 1);
		Triangles.Add(Base + 1); Triangles.Add(Base + 2); Triangles.Add(Base + 3);
	}

	StreakMesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, false);
}

void ADashTrailActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;

	const float Alpha = FMath::Clamp(1.0f - Age / FMath::Max(0.01f, LifeTime), 0.0f, 1.0f);
	if (StreakMaterial)
	{
		FLinearColor Tint = DashColor;
		Tint.A *= Alpha;
		StreakMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Tint);
	}

	if (Age >= LifeTime)
	{
		Destroy();
	}
}
