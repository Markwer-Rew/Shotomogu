#include "Effects/GravitonBlastActor.h"

#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "BrainComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	const FLinearColor BlastColor(2.0f, 0.7f, 8.0f, 0.95f);
	constexpr float SlowSpeedMultiplier = 0.3f;
	constexpr float SlowTimeDilation = 0.55f;

	UTexture2D* GetGravitonWhiteTexture()
	{
		static TStrongObjectPtr<UTexture2D> WhiteTexture;
		if (!WhiteTexture.IsValid())
		{
			const int32 Size = 32;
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

	UMaterialInterface* GetGravitonBaseMaterial()
	{
		static TStrongObjectPtr<UMaterialInterface> BaseMaterial;
		if (!BaseMaterial.IsValid())
		{
			BaseMaterial.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent")));
		}
		return BaseMaterial.Get();
	}
}

AGravitonBlastActor::AGravitonBlastActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	Mesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("BlastMesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCastShadow(false);
	Mesh->bUseAsyncCooking = false;
	Mesh->SetTranslucentSortPriority(85);

	InitialLifeSpan = 0.0f;
}

void AGravitonBlastActor::Init(float InRadius, float InLifeTime, float InStartDelay)
{
	Radius = FMath::Max(50.0f, InRadius);
	LifeTime = FMath::Max(0.2f, InLifeTime);
	StartDelay = FMath::Max(0.0f, InStartDelay);
	TimeAccum = 0.0f;
	Age = 0.0f;
	bBurstStarted = false;
	bFieldApplied = false;
	bFieldRestored = false;
	bVisualHidden = false;
	SetActorHiddenInGame(StartDelay > 0.0f);

	Particles.Reset();
	const int32 ParticleCount = 160;
	for (int32 Index = 0; Index < ParticleCount; ++Index)
	{
		FParticle& Particle = Particles.AddDefaulted_GetRef();
		const float Yaw = FMath::FRandRange(0.0f, 360.0f);
		const float Pitch = FMath::FRandRange(-80.0f, 80.0f);
		Particle.Direction = FRotator(Pitch, Yaw, 0.0f).Vector();
		Particle.Speed = FMath::FRandRange(160.0f, 460.0f);
		Particle.Size = FMath::FRandRange(16.0f, 38.0f);
	}

	if (UMaterialInterface* BaseMaterial = GetGravitonBaseMaterial())
	{
		Material = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (Material)
		{
			Material->SetTextureParameterValue(TEXT("SlateUI"), GetGravitonWhiteTexture());
			Material->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			Material->SetVectorParameterValue(TEXT("TintColorAndOpacity"), BlastColor);
		}
	}

	if (StartDelay <= 0.0f)
	{
		bBurstStarted = true;
		SetActorHiddenInGame(false);
		ApplyField();
		RebuildParticles();
	}
}

void AGravitonBlastActor::SetTargetActor(AActor* InTarget)
{
	FollowTarget = InTarget;
	FollowComponent = nullptr;
	if (InTarget)
	{
		TArray<UPrimitiveComponent*> Primitives;
		InTarget->GetComponents<UPrimitiveComponent>(Primitives);
		if (Primitives.Num() > 0)
		{
			FollowComponent = Primitives[0];
		}
		else
		{
			FollowComponent = InTarget->GetRootComponent();
		}

		InTarget->OnActorHit.AddDynamic(this, &AGravitonBlastActor::HandleTargetHit);
	}
}

void AGravitonBlastActor::HideTargetVisuals()
{
	if (bTargetHidden)
	{
		return;
	}

	UObject* TargetObject = FollowComponent.IsValid() ? static_cast<UObject*>(FollowComponent.Get()) : static_cast<UObject*>(FollowTarget.Get());
	if (!TargetObject)
	{
		return;
	}

	AActor* TargetActor = FollowComponent.IsValid() ? FollowComponent->GetOwner() : FollowTarget.Get();
	if (!TargetActor)
	{
		return;
	}

	TArray<UPrimitiveComponent*> Primitives;
	TargetActor->GetComponents<UPrimitiveComponent>(Primitives);
	for (UPrimitiveComponent* Primitive : Primitives)
	{
		if (Primitive)
		{
			Primitive->SetVisibility(false, true);
			Primitive->SetHiddenInGame(true, true);
		}
	}
	bTargetHidden = true;
}

void AGravitonBlastActor::HandleTargetHit(AActor* SelfActor, AActor* OtherActor, FVector NormalImpulse, const FHitResult& Hit)
{
	// Hide the huge well sphere the instant the projectile impacts.
	HideTargetVisuals();
	SetActorLocation(Hit.ImpactPoint);
}

void AGravitonBlastActor::ApplyField()
{
	if (bFieldApplied)
	{
		return;
	}
	bFieldApplied = true;

	HideTargetVisuals();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector Origin = GetActorLocation();
	AActor* OwnerActor = GetOwner();
	APawn* IgnoredPawn = Cast<APawn>(OwnerActor);
	if (!IgnoredPawn)
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			IgnoredPawn = PC->GetPawn();
		}
	}

	TArray<AActor*> Pawns;
	UGameplayStatics::GetAllActorsOfClass(World, APawn::StaticClass(), Pawns);

	for (AActor* Actor : Pawns)
	{
		APawn* Pawn = Cast<APawn>(Actor);
		if (!Pawn || Pawn == IgnoredPawn)
		{
			continue;
		}
		if (FVector::Dist(Pawn->GetActorLocation(), Origin) > Radius)
		{
			continue;
		}

		AAIController* AI = Cast<AAIController>(Pawn->GetController());
		if (!AI)
		{
			// Only affect AI controlled pawns.
			continue;
		}

		FSlowEntry Entry;
		Entry.Pawn = Pawn;
		Entry.OriginalDilation = Pawn->CustomTimeDilation;

		if (ACharacter* Character = Cast<ACharacter>(Pawn))
		{
			if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
			{
				Entry.OriginalSpeed = Movement->MaxWalkSpeed;
				Movement->StopMovementImmediately();
				Movement->MaxWalkSpeed = Entry.OriginalSpeed * SlowSpeedMultiplier;
			}
			if (USkeletalMeshComponent* MeshComponent = Character->GetMesh())
			{
				if (UAnimInstance* AnimInstance = MeshComponent->GetAnimInstance())
				{
					AnimInstance->Montage_Stop(0.1f);
				}
			}
		}

		// Force interrupt all current actions and stop the behaviour tree momentarily.
		AI->StopMovement();
		if (UBrainComponent* Brain = AI->GetBrainComponent())
		{
			Brain->PauseLogic(TEXT("Graviton"));
		}
		Pawn->CustomTimeDilation = Entry.OriginalDilation * SlowTimeDilation;

		SlowEntries.Add(Entry);
	}
}

void AGravitonBlastActor::RestoreField()
{
	if (bFieldRestored)
	{
		return;
	}
	bFieldRestored = true;

	for (const FSlowEntry& Entry : SlowEntries)
	{
		APawn* Pawn = Entry.Pawn.Get();
		if (!Pawn)
		{
			continue;
		}

		if (AAIController* AI = Cast<AAIController>(Pawn->GetController()))
		{
			if (UBrainComponent* Brain = AI->GetBrainComponent())
			{
				Brain->ResumeLogic(TEXT("Graviton"));
			}
		}

		if (ACharacter* Character = Cast<ACharacter>(Pawn))
		{
			if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
			{
				Movement->MaxWalkSpeed = Entry.OriginalSpeed;
			}
		}

		Pawn->CustomTimeDilation = Entry.OriginalDilation;
	}

	SlowEntries.Reset();
}

void AGravitonBlastActor::RebuildParticles()
{
	if (!Mesh)
	{
		return;
	}

	const FVector LocalOrigin = GetActorLocation();
	const float Alpha = FMath::Clamp(Age / LifeTime, 0.0f, 1.0f);

	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
	TArray<FProcMeshTangent> Tangents;

	FVector CameraView = ViewLocation;
	if (CameraView.IsNearlyZero())
	{
		CameraView = LocalOrigin + FVector(0.0f, 0.0f, 500.0f);
	}

	FVector FlashToView = CameraView - LocalOrigin;
	FlashToView.Z = 0.0f;
	FVector FlashSide = FVector::CrossProduct(FlashToView.GetSafeNormal(), FVector::UpVector).GetSafeNormal();
	if (FlashSide.IsNearlyZero())
	{
		FlashSide = FVector::RightVector;
	}
	const FVector FlashUp = FVector::UpVector;

	// Bright core flash at the start of the burst.
	if (Age < 0.4f)
	{
		const float FlashT = FMath::Clamp(Age / 0.4f, 0.0f, 1.0f);
		const float FlashSize = 70.0f + 300.0f * FlashT;
		const int32 Base = Vertices.Num();
		Vertices.Add(-FlashSide * FlashSize - FlashUp * FlashSize);
		Vertices.Add(FlashSide * FlashSize - FlashUp * FlashSize);
		Vertices.Add(FlashSide * FlashSize + FlashUp * FlashSize);
		Vertices.Add(-FlashSide * FlashSize + FlashUp * FlashSize);
		for (int32 Vertex = 0; Vertex < 4; ++Vertex)
		{
			Normals.Add(FlashToView.GetSafeNormal());
			Colors.Add(FLinearColor::White);
			Tangents.Add(FProcMeshTangent(FlashSide, false));
		}
		UVs.Add(FVector2D(0.0f, 0.0f));
		UVs.Add(FVector2D(1.0f, 0.0f));
		UVs.Add(FVector2D(1.0f, 1.0f));
		UVs.Add(FVector2D(0.0f, 1.0f));
		Triangles.Add(Base + 0); Triangles.Add(Base + 1); Triangles.Add(Base + 2);
		Triangles.Add(Base + 0); Triangles.Add(Base + 2); Triangles.Add(Base + 3);
		Triangles.Add(Base + 0); Triangles.Add(Base + 2); Triangles.Add(Base + 1);
		Triangles.Add(Base + 0); Triangles.Add(Base + 3); Triangles.Add(Base + 2);
	}

	// Expanding ground ring.
	{
		const float RingT = FMath::Clamp(Age / LifeTime, 0.0f, 1.0f);
		const float RingRadius = 60.0f + (Radius * 0.85f) * RingT;
		const float RingWidth = 9.0f;
		const int32 RingSegments = 32;
		const int32 RingBase = Vertices.Num();
		for (int32 Index = 0; Index <= RingSegments; ++Index)
		{
			const float Angle = (2.0f * PI * Index) / RingSegments;
			const FVector Dir(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f);
			Vertices.Add(Dir * (RingRadius + RingWidth) + FVector(0.0f, 0.0f, 3.0f));
			Vertices.Add(Dir * (RingRadius - RingWidth) + FVector(0.0f, 0.0f, 3.0f));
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
			const int32 A = RingBase + Index * 2;
			Triangles.Add(A + 0); Triangles.Add(A + 1); Triangles.Add(A + 2);
			Triangles.Add(A + 1); Triangles.Add(A + 3); Triangles.Add(A + 2);
			Triangles.Add(A + 0); Triangles.Add(A + 2); Triangles.Add(A + 1);
			Triangles.Add(A + 1); Triangles.Add(A + 2); Triangles.Add(A + 3);
		}
	}

	for (const FParticle& Particle : Particles)
	{
		const FVector WorldCenter = LocalOrigin + Particle.Direction * (Particle.Speed * Age);
		const FVector Center = WorldCenter - LocalOrigin;

		FVector ToView = CameraView - WorldCenter;
		ToView.Z = 0.0f;
		FVector Side = FVector::CrossProduct(ToView.GetSafeNormal(), FVector::UpVector).GetSafeNormal();
		if (Side.IsNearlyZero())
		{
			Side = FVector::RightVector;
		}
		const FVector Up = FVector::UpVector;
		const float Size = Particle.Size * (1.0f - 0.45f * Alpha);

		const int32 Base = Vertices.Num();
		Vertices.Add(Center - Side * Size - Up * Size);
		Vertices.Add(Center + Side * Size - Up * Size);
		Vertices.Add(Center + Side * Size + Up * Size);
		Vertices.Add(Center - Side * Size + Up * Size);

		const FVector Normal = ToView.GetSafeNormal();
		Normals.Add(Normal);
		Normals.Add(Normal);
		Normals.Add(Normal);
		Normals.Add(Normal);

		// Radial gradient makes each particle a soft glowing dot.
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

	Mesh->ClearAllMeshSections();
	Mesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, false);
	if (Material)
	{
		Mesh->SetMaterial(0, Material);
	}
}

void AGravitonBlastActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	TimeAccum += DeltaSeconds;

	if (!bBurstStarted)
	{
		if (TimeAccum < StartDelay)
		{
			if (USceneComponent* TargetComponent = FollowComponent.Get())
			{
				SetActorLocation(TargetComponent->GetComponentLocation());
				// Fallback: the blueprint scales its sphere to 12 on impact.
				if (TargetComponent->GetComponentScale().GetMax() > 2.0f)
				{
					HideTargetVisuals();
				}
			}
			else if (AActor* Target = FollowTarget.Get())
			{
				SetActorLocation(Target->GetActorLocation());
			}
			return;
		}
		bBurstStarted = true;
		SetActorHiddenInGame(false);
		ApplyField();
	}

	// Cache the camera position for billboard orientation.
	if (ViewLocation.IsNearlyZero())
	{
		if (UWorld* World = GetWorld())
		{
			if (APlayerController* PC = World->GetFirstPlayerController())
			{
				if (PC->PlayerCameraManager)
				{
					ViewLocation = PC->PlayerCameraManager->GetCameraLocation();
				}
			}
		}
	}

	if (!bVisualHidden)
	{
		Age += DeltaSeconds;
		RebuildParticles();

		const float Fade = FMath::Pow(1.0f - FMath::Clamp(Age / LifeTime, 0.0f, 1.0f), 1.4f);
		if (Material)
		{
			FLinearColor Tint = BlastColor;
			Tint.A = 0.95f * Fade;
			Material->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Tint);
		}

		if (Age >= LifeTime)
		{
			bVisualHidden = true;
			SetActorHiddenInGame(true);
		}
	}

	if (bFieldApplied && !bFieldRestored && TimeAccum >= StartDelay + SlowDuration)
	{
		RestoreField();
	}

	if (bFieldRestored && TimeAccum >= StartDelay + SlowDuration + 0.2f)
	{
		Destroy();
	}
}

void AGravitonBlastActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RestoreField();
	Super::EndPlay(EndPlayReason);
}
