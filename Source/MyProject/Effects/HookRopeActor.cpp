#include "Effects/HookRopeActor.h"

#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	const FLinearColor RopeColor(0.2f, 1.4f, 4.0f, 0.85f);

	UTexture2D* GetRopeWhiteTexture()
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

	UMaterialInterface* GetRopeBaseMaterial()
	{
		static TStrongObjectPtr<UMaterialInterface> BaseMaterial;
		if (!BaseMaterial.IsValid())
		{
			BaseMaterial.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent")));
		}
		return BaseMaterial.Get();
	}
}

AHookRopeActor::AHookRopeActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	RopeMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("RopeMesh"));
	SetRootComponent(RopeMesh);
	RopeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RopeMesh->SetGenerateOverlapEvents(false);
	RopeMesh->SetCastShadow(false);
	RopeMesh->bUseAsyncCooking = false;
	RopeMesh->SetTranslucentSortPriority(58);

	InitialLifeSpan = 0.0f;

	if (UMaterialInterface* BaseMaterial = GetRopeBaseMaterial())
	{
		RopeMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (RopeMaterial)
		{
			RopeMaterial->SetTextureParameterValue(TEXT("SlateUI"), GetRopeWhiteTexture());
			RopeMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			RopeMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), RopeColor);
		}
	}
}

void AHookRopeActor::SetTint(const FLinearColor& Tint)
{
	if (RopeMaterial)
	{
		RopeMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Tint);
	}
}

void AHookRopeActor::SetPoints(const FVector& InStart, const FVector& InEnd)
{
	StartPoint = InStart;
	EndPoint = InEnd;

	if (!RopeMesh)
	{
		return;
	}

	// Build the rope in the actor local space so it lines up with the hand.
	const FVector LocalStart = StartPoint - GetActorLocation();
	const FVector LocalEnd = EndPoint - GetActorLocation();

	const FVector Direction = (LocalEnd - LocalStart).GetSafeNormal();
	if (Direction.IsNearlyZero())
	{
		return;
	}

	FVector Side = FVector::CrossProduct(Direction, FVector::UpVector).GetSafeNormal();
	if (Side.IsNearlyZero())
	{
		Side = FVector::CrossProduct(Direction, FVector::RightVector).GetSafeNormal();
	}
	const FVector Up = FVector::CrossProduct(Side, Direction).GetSafeNormal();

	const float Width = 3.5f;
	const FVector OffsetA = Side * Width;
	const FVector OffsetB = Up * Width;

	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
	TArray<FProcMeshTangent> Tangents;

	const auto AddQuad = [&](const FVector& Axis)
	{
		const int32 Base = Vertices.Num();
		Vertices.Add(LocalStart - Axis);
		Vertices.Add(LocalStart + Axis);
		Vertices.Add(LocalEnd - Axis);
		Vertices.Add(LocalEnd + Axis);
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Normals.Add(FVector::UpVector);
			UVs.Add(FVector2D::ZeroVector);
			Colors.Add(FLinearColor::White);
			Tangents.Add(FProcMeshTangent(Axis.GetSafeNormal(), false));
		}
		Triangles.Add(Base + 0); Triangles.Add(Base + 1); Triangles.Add(Base + 2);
		Triangles.Add(Base + 1); Triangles.Add(Base + 3); Triangles.Add(Base + 2);
		Triangles.Add(Base + 0); Triangles.Add(Base + 2); Triangles.Add(Base + 1);
		Triangles.Add(Base + 1); Triangles.Add(Base + 2); Triangles.Add(Base + 3);
	};

	AddQuad(OffsetA);
	AddQuad(OffsetB);

	RopeMesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, false);
	if (RopeMaterial)
	{
		RopeMesh->SetMaterial(0, RopeMaterial);
	}
}

void AHookRopeActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;

	if (RopeMaterial)
	{
		const float Pulse = 0.7f + 0.3f * FMath::Sin(Age * 12.0f);
		FLinearColor Tint = RopeColor;
		Tint.A = 0.85f * Pulse;
		RopeMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Tint);
	}
}
