#include "Effects/GrenadeProjectileActor.h"

#include "Components/PointLightComponent.h"
#include "Effects/GrenadeExplosionActor.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	const FLinearColor GrenadeColor(7.0f, 3.0f, 0.6f, 1.0f);
	constexpr float GravityZ = -980.0f;
	constexpr float GrenadeRadius = 9.0f;

	UTexture2D* GetProjectileWhiteTexture()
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

	UMaterialInterface* GetProjectileBaseMaterial()
	{
		static TStrongObjectPtr<UMaterialInterface> BaseMaterial;
		if (!BaseMaterial.IsValid())
		{
			BaseMaterial.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent")));
		}
		return BaseMaterial.Get();
	}

	void BuildBall(UProceduralMeshComponent* TargetMesh)
	{
		TArray<FVector> Vertices;
		TArray<int32> Triangles;
		TArray<FVector> Normals;
		TArray<FVector2D> UVs;
		TArray<FLinearColor> Colors;
		TArray<FProcMeshTangent> Tangents;

		const int32 Rings = 10;
		const int32 Segments = 16;
		for (int32 Ring = 0; Ring <= Rings; ++Ring)
		{
			const float V = static_cast<float>(Ring) / Rings;
			const float Phi = PI * V;
			for (int32 Segment = 0; Segment <= Segments; ++Segment)
			{
				const float U = static_cast<float>(Segment) / Segments;
				const float Theta = 2.0f * PI * U;
				const FVector Normal(
					FMath::Sin(Phi) * FMath::Cos(Theta),
					FMath::Sin(Phi) * FMath::Sin(Theta),
					FMath::Cos(Phi));
				Vertices.Add(Normal * GrenadeRadius);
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

		TargetMesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, false);
	}
}

AGrenadeProjectileActor::AGrenadeProjectileActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	BallMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("GrenadeMesh"));
	SetRootComponent(BallMesh);
	BallMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BallMesh->SetGenerateOverlapEvents(false);
	BallMesh->SetCastShadow(false);
	BallMesh->bUseAsyncCooking = false;
	BallMesh->SetTranslucentSortPriority(65);

	GlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("GlowLight"));
	GlowLight->SetupAttachment(BallMesh);
	GlowLight->SetIntensity(2600.0f);
	GlowLight->SetAttenuationRadius(320.0f);
	GlowLight->SetLightColor(FLinearColor(1.0f, 0.42f, 0.08f));
	GlowLight->SetCastShadows(false);

	InitialLifeSpan = 0.0f;
}

void AGrenadeProjectileActor::Launch(const FVector& InVelocity, bool bInExplodeOnImpact, float InFuseTime)
{
	Velocity = InVelocity;
	bExplodeOnImpact = bInExplodeOnImpact;
	FuseTime = FMath::Max(0.2f, InFuseTime);
	Age = 0.0f;

	BuildBall(BallMesh);
	if (UMaterialInterface* BaseMaterial = GetProjectileBaseMaterial())
	{
		BallMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (BallMaterial)
		{
			BallMaterial->SetTextureParameterValue(TEXT("SlateUI"), GetProjectileWhiteTexture());
			BallMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			BallMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), GrenadeColor);
			BallMesh->SetMaterial(0, BallMaterial);
		}
	}
}

void AGrenadeProjectileActor::Explode()
{
	if (bExploded)
	{
		return;
	}
	bExploded = true;

	UWorld* World = GetWorld();
	if (!World)
	{
		Destroy();
		return;
	}

	const FVector Location = GetActorLocation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AGrenadeExplosionActor* Explosion = World->SpawnActor<AGrenadeExplosionActor>(AGrenadeExplosionActor::StaticClass(), Location, FRotator::ZeroRotator, SpawnParams))
	{
		Explosion->Init(BlastRadius, 0.95f);
	}

	TArray<AActor*> IgnoredActors;
	UGameplayStatics::ApplyRadialDamage(World, Damage, Location, BlastRadius, UDamageType::StaticClass(),
		IgnoredActors, this, GetInstigatorController(), true);

	Destroy();
}

void AGrenadeProjectileActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bExploded)
	{
		return;
	}

	Age += DeltaSeconds;
	Velocity.Z += GravityZ * DeltaSeconds;

	const FVector OldLocation = GetActorLocation();
	const FVector NewLocation = OldLocation + Velocity * DeltaSeconds;

	UWorld* World = GetWorld();
	if (World)
	{
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(GrenadeFlight), false, this);
		QueryParams.AddIgnoredActor(this);
		if (AActor* OwnerActor = GetOwner())
		{
			QueryParams.AddIgnoredActor(OwnerActor);
		}

		FHitResult Hit;
		if (World->LineTraceSingleByChannel(Hit, OldLocation, NewLocation, ECC_Visibility, QueryParams) && Hit.bBlockingHit)
		{
			SetActorLocation(Hit.ImpactPoint);
			Explode();
			return;
		}
	}

	SetActorLocation(NewLocation);
	if (!Velocity.IsNearlyZero())
	{
		SetActorRotation(Velocity.Rotation());
	}

	if (Age >= FuseTime)
	{
		Explode();
	}
}
