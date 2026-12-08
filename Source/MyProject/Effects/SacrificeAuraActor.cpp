#include "Effects/SacrificeAuraActor.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	const FLinearColor OverloadColor(5.0f, 0.35f, 0.06f, 1.0f);

	UTexture2D* GetAuraWhiteTexture()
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

	UMaterialInterface* GetAuraBaseMaterial()
	{
		static TStrongObjectPtr<UMaterialInterface> BaseMaterial;
		if (!BaseMaterial.IsValid())
		{
			BaseMaterial.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent")));
		}
		return BaseMaterial.Get();
	}
}

ASacrificeAuraActor::ASacrificeAuraActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	AuraSphere = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AuraSphere"));
	AuraSphere->SetupAttachment(Root);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereAsset.Succeeded())
	{
		AuraSphere->SetStaticMesh(SphereAsset.Object);
	}
	AuraSphere->SetRelativeLocation(FVector(0.0f, 0.0f, 50.0f));
	AuraSphere->SetRelativeScale3D(FVector(1.25f));
	AuraSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AuraSphere->SetGenerateOverlapEvents(false);
	AuraSphere->SetCastShadow(false);
	AuraSphere->SetTranslucentSortPriority(55);

	GroundRing = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("GroundRing"));
	GroundRing->SetupAttachment(Root);
	GroundRing->SetRelativeLocation(FVector(0.0f, 0.0f, 5.0f));
	GroundRing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GroundRing->SetGenerateOverlapEvents(false);
	GroundRing->SetCastShadow(false);
	GroundRing->SetTranslucentSortPriority(55);

	AuraLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("AuraLight"));
	AuraLight->SetupAttachment(Root);
	AuraLight->SetRelativeLocation(FVector(0.0f, 0.0f, 60.0f));
	AuraLight->SetLightColor(FLinearColor(1.0f, 0.12f, 0.02f));
	AuraLight->SetIntensity(5000.0f);
	AuraLight->SetAttenuationRadius(380.0f);
	AuraLight->SetCastShadows(false);

	InitialLifeSpan = 0.0f;
}

void ASacrificeAuraActor::Init(AActor* InFollowTarget, float InDuration)
{
	FollowTarget = InFollowTarget;
	Duration = FMath::Max(0.1f, InDuration);
	Age = 0.0f;

	if (UMaterialInterface* BaseMaterial = GetAuraBaseMaterial())
	{
		SphereMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (SphereMaterial)
		{
			SphereMaterial->SetTextureParameterValue(TEXT("SlateUI"), GetAuraWhiteTexture());
			SphereMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			SphereMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), FLinearColor(OverloadColor.R, OverloadColor.G, OverloadColor.B, 0.22f));
			AuraSphere->SetMaterial(0, SphereMaterial);
		}

		RingMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (RingMaterial)
		{
			RingMaterial->SetTextureParameterValue(TEXT("SlateUI"), GetAuraWhiteTexture());
			RingMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			RingMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), FLinearColor(OverloadColor.R, OverloadColor.G, OverloadColor.B, 0.9f));
			GroundRing->SetMaterial(0, RingMaterial);
		}
	}

	BuildRing();

	if (AActor* Target = FollowTarget.Get())
	{
		SetActorLocation(Target->GetActorLocation());
	}
}

void ASacrificeAuraActor::BuildRing()
{
	const int32 Segments = 64;
	const float InnerRadius = 0.86f;

	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
	TArray<FProcMeshTangent> Tangents;

	for (int32 Index = 0; Index <= Segments; ++Index)
	{
		const float Angle = 2.0f * PI * Index / Segments;
		const float CosA = FMath::Cos(Angle);
		const float SinA = FMath::Sin(Angle);
		Vertices.Add(FVector(CosA * InnerRadius, SinA * InnerRadius, 0.0f));
		Vertices.Add(FVector(CosA, SinA, 0.0f));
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

	GroundRing->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, false);
	GroundRing->SetRelativeScale3D(FVector(85.0f));
}

void ASacrificeAuraActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;

	if (AActor* Target = FollowTarget.Get())
	{
		SetActorLocation(Target->GetActorLocation());
	}

	const float Alpha = FMath::Clamp(1.0f - Age / FMath::Max(0.01f, Duration), 0.0f, 1.0f);
	const float Pulse = 0.75f + 0.25f * FMath::Sin(Age * 9.0f);

	if (SphereMaterial)
	{
		FLinearColor Tint(OverloadColor.R, OverloadColor.G, OverloadColor.B, 0.22f * Alpha * Pulse);
		SphereMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Tint);
	}
	if (RingMaterial)
	{
		FLinearColor Tint(OverloadColor.R, OverloadColor.G, OverloadColor.B, 0.9f * Alpha * Pulse);
		RingMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Tint);
	}
	if (AuraLight)
	{
		AuraLight->SetIntensity(5000.0f * Alpha * Pulse);
		GroundRing->AddLocalRotation(FRotator(0.0f, 60.0f * DeltaSeconds, 0.0f));
	}

	if (Age >= Duration)
	{
		Destroy();
	}
}
