#include "Effects/SacrificeAuraActor.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	const FLinearColor FireOrange(7.0f, 1.6f, 0.18f, 1.0f);
	const FLinearColor FireCore(10.0f, 6.0f, 2.0f, 1.0f);
	const FLinearColor EmberColor(9.0f, 3.2f, 0.5f, 1.0f);

	float HashNoise(int32 X, int32 Y)
	{
		float H = FMath::Sin(static_cast<float>(X) * 127.1f + static_cast<float>(Y) * 311.7f) * 43758.5453f;
		return H - FMath::FloorToFloat(H);
	}

	float ValueNoise(float X, float Y)
	{
		const int32 X0 = FMath::FloorToInt(X);
		const int32 Y0 = FMath::FloorToInt(Y);
		const float FX = X - X0;
		const float FY = Y - Y0;
		const float SX = FX * FX * (3.0f - 2.0f * FX);
		const float SY = FY * FY * (3.0f - 2.0f * FY);

		const float A = HashNoise(X0, Y0);
		const float B = HashNoise(X0 + 1, Y0);
		const float C = HashNoise(X0, Y0 + 1);
		const float D = HashNoise(X0 + 1, Y0 + 1);

		return FMath::Lerp(FMath::Lerp(A, B, SX), FMath::Lerp(C, D, SX), SY);
	}

	float FbmNoise(float X, float Y)
	{
		return 0.55f * ValueNoise(X, Y) + 0.3f * ValueNoise(X * 2.1f, Y * 2.1f) + 0.15f * ValueNoise(X * 4.3f, Y * 4.3f);
	}

	UTexture2D* GetFlameTexture()
	{
		static TStrongObjectPtr<UTexture2D> FlameTexture;
		if (!FlameTexture.IsValid())
		{
			const int32 Width = 64;
			const int32 Height = 128;
			UTexture2D* Texture = UTexture2D::CreateTransient(Width, Height, PF_B8G8R8A8);
			if (Texture)
			{
				Texture->SRGB = true;
				Texture->Filter = TF_Bilinear;
				Texture->NeverStream = true;
				FTexture2DMipMap& Mip = Texture->GetPlatformData()->Mips[0];
				FColor* Pixels = static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
				for (int32 Y = 0; Y < Height; ++Y)
				{
					const float V = 1.0f - static_cast<float>(Y) / (Height - 1); // 1 at the bottom
					for (int32 X = 0; X < Width; ++X)
					{
						const float U = static_cast<float>(X) / (Width - 1);
						const float DX = FMath::Abs(2.0f * U - 1.0f);

						// Flame silhouette: wide at the base, tapered tip with wispy edges.
						const float WidthFactor = 0.2f + 0.72f * FMath::Sqrt(V);
						float Shape = FMath::Clamp(1.0f - DX / FMath::Max(0.05f, WidthFactor), 0.0f, 1.0f);
						Shape = FMath::Pow(Shape, 1.4f) * FMath::Pow(V, 1.05f);

						// Organic breakup.
						const float Noise = FbmNoise(U * 5.0f, V * 3.0f + 7.0f);
						const float Breakup = FMath::Clamp(0.55f + 0.75f * Noise, 0.0f, 1.0f);
						const float Alpha = FMath::Clamp(Shape * Breakup * 1.35f, 0.0f, 1.0f);

						const uint8 White = static_cast<uint8>(255.0f * FMath::Clamp(0.55f + 0.45f * Noise, 0.0f, 1.0f));
						Pixels[Y * Width + X] = FColor(White, White, White, static_cast<uint8>(Alpha * 255.0f));
					}
				}
				Mip.BulkData.Unlock();
				Texture->UpdateResource();
			}
			FlameTexture.Reset(Texture);
		}
		return FlameTexture.Get();
	}

	UTexture2D* GetEmberTexture()
	{
		static TStrongObjectPtr<UTexture2D> EmberTexture;
		if (!EmberTexture.IsValid())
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
			EmberTexture.Reset(Texture);
		}
		return EmberTexture.Get();
	}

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

	GroundRing = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("GroundRing"));
	GroundRing->SetupAttachment(Root);
	GroundRing->SetRelativeLocation(FVector(0.0f, 0.0f, 5.0f));
	GroundRing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GroundRing->SetGenerateOverlapEvents(false);
	GroundRing->SetCastShadow(false);
	GroundRing->SetTranslucentSortPriority(55);

	FlameMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("FlameMesh"));
	FlameMesh->SetupAttachment(Root);
	FlameMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FlameMesh->SetGenerateOverlapEvents(false);
	FlameMesh->SetCastShadow(false);
	FlameMesh->bUseAsyncCooking = false;
	FlameMesh->SetTranslucentSortPriority(70);

	AuraLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("AuraLight"));
	AuraLight->SetupAttachment(Root);
	AuraLight->SetRelativeLocation(FVector(0.0f, 0.0f, 80.0f));
	AuraLight->SetLightColor(FLinearColor(1.0f, 0.4f, 0.06f));
	AuraLight->SetIntensity(3200.0f);
	AuraLight->SetAttenuationRadius(320.0f);
	AuraLight->SetCastShadows(false);

	InitialLifeSpan = 0.0f;
}

void ASacrificeAuraActor::Init(AActor* InFollowTarget, float InDuration)
{
	FollowTarget = InFollowTarget;
	Duration = FMath::Max(0.1f, InDuration);
	Age = 0.0f;
	bBonesResolved = false;

	if (const ACharacter* Character = Cast<ACharacter>(InFollowTarget))
	{
		TargetMesh = Character->GetMesh();
	}

	if (UMaterialInterface* BaseMaterial = GetAuraBaseMaterial())
	{
		RingMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (RingMaterial)
		{
			RingMaterial->SetTextureParameterValue(TEXT("SlateUI"), GetAuraWhiteTexture());
			RingMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			RingMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), FLinearColor(FireOrange.R, FireOrange.G, FireOrange.B, 0.85f));
			GroundRing->SetMaterial(0, RingMaterial);
		}

		FlameMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (FlameMaterial)
		{
			FlameMaterial->SetTextureParameterValue(TEXT("SlateUI"), GetFlameTexture());
			FlameMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			FlameMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), FireOrange);
		}

		CoreFlameMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (CoreFlameMaterial)
		{
			CoreFlameMaterial->SetTextureParameterValue(TEXT("SlateUI"), GetFlameTexture());
			CoreFlameMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			CoreFlameMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), FireCore);
		}

		EmberMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (EmberMaterial)
		{
			EmberMaterial->SetTextureParameterValue(TEXT("SlateUI"), GetEmberTexture());
			EmberMaterial->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
			EmberMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), EmberColor);
		}
	}

	BuildRing();
	InitFlames();
	RebuildFlames();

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
		UVs.Add(FVector2D(0.5f, 0.5f));
		UVs.Add(FVector2D(0.5f, 0.5f));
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

void ASacrificeAuraActor::ResolveArmBones()
{
	bBonesResolved = true;
	USkeletalMeshComponent* Mesh = TargetMesh.Get();
	if (!Mesh)
	{
		return;
	}

	LowerArmBones[0] = NAME_None;
	LowerArmBones[1] = NAME_None;
	HandBones[0] = NAME_None;
	HandBones[1] = NAME_None;

	const int32 BoneCount = Mesh->GetNumBones();
	for (int32 Index = 0; Index < BoneCount; ++Index)
	{
		const FName BoneName = Mesh->GetBoneName(Index);
		const FString Lower = BoneName.ToString().ToLower();

		const bool bLeft = Lower.Contains(TEXT("left"));
		const bool bRight = Lower.Contains(TEXT("right"));
		if (!bLeft && !bRight)
		{
			continue;
		}
		const int32 Side = bLeft ? 0 : 1;

		if (Lower == TEXT("leftforearm") || Lower == TEXT("rightforearm") ||
			Lower == TEXT("lowerarm_l") || Lower == TEXT("lowerarm_r"))
		{
			LowerArmBones[Side] = BoneName;
		}
		else if (Lower == TEXT("lefthand") || Lower == TEXT("righthand") ||
			Lower == TEXT("hand_l") || Lower == TEXT("hand_r"))
		{
			HandBones[Side] = BoneName;
		}
	}
}

FVector ASacrificeAuraActor::GetFlamePosition(const FFlameState& Flame) const
{
	USkeletalMeshComponent* Mesh = TargetMesh.Get();
	if (Mesh && bBonesResolved && LowerArmBones[Flame.ArmIndex].IsValid() && HandBones[Flame.ArmIndex].IsValid())
	{
		const FVector Elbow = Mesh->GetBoneLocation(LowerArmBones[Flame.ArmIndex], EBoneSpaces::WorldSpace);
		const FVector Hand = Mesh->GetBoneLocation(HandBones[Flame.ArmIndex], EBoneSpaces::WorldSpace);
		const FVector ArmPoint = FMath::Lerp(Elbow, Hand, Flame.AlongArm);
		const FVector ArmDir = (Hand - Elbow).GetSafeNormal();
		FVector Side = FVector::CrossProduct(ArmDir, FVector::UpVector).GetSafeNormal();
		if (Side.IsNearlyZero())
		{
			Side = FVector::RightVector;
		}
		const FVector ArmUp = FVector::CrossProduct(Side, ArmDir).GetSafeNormal();

		const FVector Offset = Side * FMath::Cos(Flame.AroundAngle) * Flame.AroundRadius
			+ ArmUp * FMath::Sin(Flame.AroundAngle) * Flame.AroundRadius;
		const float Wobble = FMath::Sin(Flame.Phase + Age * 14.0f) * 1.6f;
		return ArmPoint + Offset + FVector(Wobble, Wobble * 0.5f, Flame.Rise * Flame.Age);
	}

	AActor* Target = FollowTarget.Get();
	const FVector Base = Target ? Target->GetActorLocation() : GetActorLocation();
	const float SideSign = (Flame.ArmIndex == 0) ? -1.0f : 1.0f;
	return Base + FVector(25.0f, SideSign * 30.0f, 60.0f) + FVector(0.0f, 0.0f, Flame.Rise * Flame.Age);
}

void ASacrificeAuraActor::InitFlames()
{
	Flames.Reset();
	Cores.Reset();
	Embers.Reset();

	for (int32 Arm = 0; Arm < 2; ++Arm)
	{
		for (int32 Index = 0; Index < 20; ++Index)
		{
			FFlameState Flame;
			RespawnFlame(Flame, 0);
			Flame.ArmIndex = Arm;
			Flame.Age = FMath::FRandRange(0.0f, Flame.Life);
			Flames.Add(Flame);
		}
		for (int32 Index = 0; Index < 12; ++Index)
		{
			FFlameState Core;
			RespawnFlame(Core, 1);
			Core.ArmIndex = Arm;
			Core.Age = FMath::FRandRange(0.0f, Core.Life);
			Cores.Add(Core);
		}
	}
	for (int32 Index = 0; Index < 16; ++Index)
	{
		FFlameState Ember;
		RespawnFlame(Ember, 2);
		Ember.Age = FMath::FRandRange(0.0f, Ember.Life);
		Embers.Add(Ember);
	}
}

void ASacrificeAuraActor::RespawnFlame(FFlameState& Flame, int32 Kind)
{
	Flame.ArmIndex = FMath::RandRange(0, 1);
	Flame.AlongArm = (Kind == 2) ? FMath::FRandRange(0.35f, 1.0f) : FMath::FRandRange(0.1f, 1.0f);
	Flame.AroundAngle = FMath::FRandRange(0.0f, 2.0f * PI);
	Flame.AroundRadius = (Kind == 2) ? FMath::FRandRange(6.0f, 14.0f) : FMath::FRandRange(3.5f, 8.0f);
	Flame.Age = 0.0f;
	Flame.Life = (Kind == 2) ? FMath::FRandRange(0.4f, 0.9f) : FMath::FRandRange(0.28f, 0.55f);
	Flame.Size = (Kind == 2) ? FMath::FRandRange(2.0f, 4.0f) : ((Kind == 1) ? FMath::FRandRange(5.0f, 9.0f) : FMath::FRandRange(8.0f, 14.0f));
	Flame.Rise = (Kind == 2) ? FMath::FRandRange(35.0f, 70.0f) : FMath::FRandRange(12.0f, 30.0f);
	Flame.Phase = FMath::FRandRange(0.0f, 2.0f * PI);
}

void ASacrificeAuraActor::RebuildFlames()
{
	if (!FlameMesh)
	{
		return;
	}

	FVector CameraView = CameraLocation;
	if (CameraView.IsNearlyZero())
	{
		CameraView = GetActorLocation() + FVector(0.0f, 0.0f, 120.0f);
	}

	const TArray<FVector2D> FlameUV = { FVector2D(0.0f, 1.0f), FVector2D(1.0f, 1.0f), FVector2D(1.0f, 0.0f), FVector2D(0.0f, 0.0f) };
	const TArray<FVector2D> EmberUV = { FVector2D(0.0f, 0.0f), FVector2D(1.0f, 0.0f), FVector2D(1.0f, 1.0f), FVector2D(0.0f, 1.0f) };

	const auto BuildLayer = [&](const TArray<FFlameState>& Source, TArray<FVector>& Verts, TArray<int32>& Tris,
		TArray<FVector>& Norms, TArray<FVector2D>& UVList, TArray<FLinearColor>& Colors, TArray<FProcMeshTangent>& Tangents,
		bool bEmber, float WidthScale)
	{
		for (const FFlameState& Flame : Source)
		{
			const float T = FMath::Clamp(Flame.Age / FMath::Max(0.01f, Flame.Life), 0.0f, 1.0f);
			const float Grow = FMath::Sin(PI * T);
			if (Grow < 0.06f)
			{
				continue;
			}

			const FVector WorldBase = GetFlamePosition(Flame);
			const FVector Base = WorldBase - GetActorLocation();
			FVector ToView = CameraView - WorldBase;
			ToView.Z = 0.0f;
			FVector Side = FVector::CrossProduct(ToView.GetSafeNormal(), FVector::UpVector).GetSafeNormal();
			if (Side.IsNearlyZero())
			{
				Side = FVector::RightVector;
			}
			const FVector Up = FVector::UpVector;

			const float Flicker = 0.75f + 0.3f * FMath::Sin(Flame.Phase + Age * 19.0f);

			if (bEmber)
			{
				const float Size = Flame.Size * (1.0f - 0.5f * T);
				const FVector BL = Base - Side * Size - Up * Size;
				const FVector BR = Base + Side * Size - Up * Size;
				const FVector TR = Base + Side * Size + Up * Size;
				const FVector TL = Base - Side * Size + Up * Size;
				const int32 Start = Verts.Num();
				Verts.Add(BL); Verts.Add(BR); Verts.Add(TR); Verts.Add(TL);
				for (int32 Vertex = 0; Vertex < 4; ++Vertex)
				{
					Norms.Add(ToView.GetSafeNormal());
					UVList.Add(EmberUV[Vertex]);
					Colors.Add(FLinearColor::White);
					Tangents.Add(FProcMeshTangent(Side, false));
				}
				Tris.Add(Start + 0); Tris.Add(Start + 1); Tris.Add(Start + 2);
				Tris.Add(Start + 0); Tris.Add(Start + 2); Tris.Add(Start + 3);
				Tris.Add(Start + 0); Tris.Add(Start + 2); Tris.Add(Start + 1);
				Tris.Add(Start + 0); Tris.Add(Start + 3); Tris.Add(Start + 2);
				continue;
			}

			const float Height = Flame.Size * Flicker * (0.5f + 0.5f * Grow) * 2.3f;
			const float Width = Flame.Size * WidthScale * (0.55f + 0.45f * Grow);

			const FVector BL = Base - Side * Width;
			const FVector BR = Base + Side * Width;
			const FVector TR = Base + Side * Width + Up * Height;
			const FVector TL = Base - Side * Width + Up * Height;

			const int32 Start = Verts.Num();
			Verts.Add(BL); Verts.Add(BR); Verts.Add(TR); Verts.Add(TL);
			for (int32 Vertex = 0; Vertex < 4; ++Vertex)
			{
				Norms.Add(ToView.GetSafeNormal());
				UVList.Add(FlameUV[Vertex]);
				Colors.Add(FLinearColor::White);
				Tangents.Add(FProcMeshTangent(Side, false));
			}
			Tris.Add(Start + 0); Tris.Add(Start + 1); Tris.Add(Start + 2);
			Tris.Add(Start + 0); Tris.Add(Start + 2); Tris.Add(Start + 3);
			Tris.Add(Start + 0); Tris.Add(Start + 2); Tris.Add(Start + 1);
			Tris.Add(Start + 0); Tris.Add(Start + 3); Tris.Add(Start + 2);
		}
	};

	TArray<FVector> OuterVerts;
	TArray<int32> OuterTris;
	TArray<FVector> OuterNorms;
	TArray<FVector2D> OuterUVs;
	TArray<FLinearColor> OuterColors;
	TArray<FProcMeshTangent> OuterTangents;
	BuildLayer(Flames, OuterVerts, OuterTris, OuterNorms, OuterUVs, OuterColors, OuterTangents, false, 0.75f);

	TArray<FVector> CoreVerts;
	TArray<int32> CoreTris;
	TArray<FVector> CoreNorms;
	TArray<FVector2D> CoreUVs;
	TArray<FLinearColor> CoreColors;
	TArray<FProcMeshTangent> CoreTangents;
	BuildLayer(Cores, CoreVerts, CoreTris, CoreNorms, CoreUVs, CoreColors, CoreTangents, false, 0.55f);

	TArray<FVector> EmberVerts;
	TArray<int32> EmberTris;
	TArray<FVector> EmberNorms;
	TArray<FVector2D> EmberUVs;
	TArray<FLinearColor> EmberColors;
	TArray<FProcMeshTangent> EmberTangents;
	BuildLayer(Embers, EmberVerts, EmberTris, EmberNorms, EmberUVs, EmberColors, EmberTangents, true, 0.0f);

	FlameMesh->ClearAllMeshSections();
	int32 Section = 0;
	if (OuterVerts.Num() > 0)
	{
		FlameMesh->CreateMeshSection_LinearColor(Section, OuterVerts, OuterTris, OuterNorms, OuterUVs, OuterColors, OuterTangents, false);
		if (FlameMaterial)
		{
			FlameMesh->SetMaterial(Section, FlameMaterial);
		}
		++Section;
	}
	if (CoreVerts.Num() > 0)
	{
		FlameMesh->CreateMeshSection_LinearColor(Section, CoreVerts, CoreTris, CoreNorms, CoreUVs, CoreColors, CoreTangents, false);
		if (CoreFlameMaterial)
		{
			FlameMesh->SetMaterial(Section, CoreFlameMaterial);
		}
		++Section;
	}
	if (EmberVerts.Num() > 0)
	{
		FlameMesh->CreateMeshSection_LinearColor(Section, EmberVerts, EmberTris, EmberNorms, EmberUVs, EmberColors, EmberTangents, false);
		if (EmberMaterial)
		{
			FlameMesh->SetMaterial(Section, EmberMaterial);
		}
	}
}

void ASacrificeAuraActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;

	if (AActor* Target = FollowTarget.Get())
	{
		SetActorLocation(Target->GetActorLocation());
	}

	if (!bBonesResolved)
	{
		ResolveArmBones();
	}

	if (UWorld* World = GetWorld())
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			if (PC->PlayerCameraManager)
			{
				CameraLocation = PC->PlayerCameraManager->GetCameraLocation();
			}
		}
	}

	const float Alpha = FMath::Clamp(1.0f - Age / FMath::Max(0.01f, Duration), 0.0f, 1.0f);
	const float Pulse = 0.8f + 0.2f * FMath::Sin(Age * 11.0f);

	const auto UpdateLayer = [&](TArray<FFlameState>& Source)
	{
		for (FFlameState& Flame : Source)
		{
			Flame.Age += DeltaSeconds;
			if (Flame.Age >= Flame.Life)
			{
				RespawnFlame(Flame, (&Source == &Flames) ? 0 : ((&Source == &Cores) ? 1 : 2));
			}
		}
	};
	UpdateLayer(Flames);
	UpdateLayer(Cores);
	UpdateLayer(Embers);

	RebuildFlames();

	if (RingMaterial)
	{
		FLinearColor Tint(FireOrange.R, FireOrange.G, FireOrange.B, 0.8f * Alpha * Pulse);
		RingMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Tint);
	}
	if (FlameMaterial)
	{
		FLinearColor Tint(FireOrange.R, FireOrange.G, FireOrange.B, 0.95f * Alpha);
		FlameMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Tint);
	}
	if (CoreFlameMaterial)
	{
		FLinearColor Tint(FireCore.R, FireCore.G, FireCore.B, 0.95f * Alpha);
		CoreFlameMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Tint);
	}
	if (EmberMaterial)
	{
		FLinearColor Tint(EmberColor.R, EmberColor.G, EmberColor.B, Alpha);
		EmberMaterial->SetVectorParameterValue(TEXT("TintColorAndOpacity"), Tint);
	}
	if (AuraLight)
	{
		AuraLight->SetIntensity(3200.0f * Alpha * Pulse);
		GroundRing->AddLocalRotation(FRotator(0.0f, 55.0f * DeltaSeconds, 0.0f));
	}

	if (Age >= Duration)
	{
		Destroy();
	}
}
