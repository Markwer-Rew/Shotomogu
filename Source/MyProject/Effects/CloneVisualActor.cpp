#include "Effects/CloneVisualActor.h"

#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/CanvasRenderTarget2D.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	const int32 MatrixSize = 512;
	const int32 MatrixColumns = 20;
	const int32 MatrixRows = 20;
	const int32 GlyphSize = MatrixSize / MatrixColumns; // ~25 px

	const TCHAR* MatrixGlyphs = TEXT("0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ");
	const FLinearColor MatrixGreen(0.3f, 1.0f, 0.45f, 1.0f);

	UMaterialInterface* GetCloneBaseMaterial()
	{
		static TStrongObjectPtr<UMaterialInterface> BaseMaterial;
		if (!BaseMaterial.IsValid())
		{
			BaseMaterial.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_CloneMatrix.M_CloneMatrix")));
			if (!BaseMaterial.IsValid())
			{
				BaseMaterial.Reset(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent")));
			}
		}
		return BaseMaterial.Get();
	}
}

ACloneVisualActor::ACloneVisualActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	CloneMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CloneMesh"));
	CloneMesh->SetupAttachment(RootScene);
	CloneMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CloneMesh->SetGenerateOverlapEvents(false);
	CloneMesh->SetCastShadow(false);
	CloneMesh->SetTranslucentSortPriority(35);
	CloneMesh->bCastDynamicShadow = false;

	InitialLifeSpan = 0.0f;
}

void ACloneVisualActor::Init(USkeletalMeshComponent* SourceMesh)
{
	if (!SourceMesh)
	{
		return;
	}

	SourceMeshWeak = SourceMesh;

	CloneMesh->SetSkeletalMeshAsset(SourceMesh->GetSkeletalMeshAsset());
	CloneMesh->SetMasterPoseComponent(SourceMesh);

	// Match the source mesh transform exactly so the clone lines up with the player.
	CloneMesh->SetRelativeLocation(SourceMesh->GetRelativeLocation());
	CloneMesh->SetRelativeRotation(SourceMesh->GetRelativeRotation());
	CloneMesh->SetWorldScale3D(SourceMesh->GetComponentScale());

	MatrixTarget = UCanvasRenderTarget2D::CreateCanvasRenderTarget2D(this, UCanvasRenderTarget2D::StaticClass(), MatrixSize, MatrixSize);
	if (MatrixTarget)
	{
		MatrixTarget->ClearColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.0f);
		MatrixTarget->OnCanvasRenderTargetUpdate.AddDynamic(this, &ACloneVisualActor::HandleCanvasUpdate);
	}

	// Random stream start positions.
	ColumnHeads.SetNum(MatrixColumns);
	ColumnSpeeds.SetNum(MatrixColumns);
	for (int32 Index = 0; Index < MatrixColumns; ++Index)
	{
		ColumnHeads[Index] = FMath::FRandRange(-static_cast<float>(MatrixRows), static_cast<float>(MatrixRows));
		ColumnSpeeds[Index] = FMath::FRandRange(3.0f, 8.0f);
	}

	ApplyMaterial();
	if (MatrixTarget)
	{
		MatrixTarget->UpdateResource();
	}
}

FVector ACloneVisualActor::GetMuzzleLocation() const
{
	// Use the player mesh hand socket (always valid) and offset it to this clone.
	if (USkeletalMeshComponent* Source = SourceMeshWeak.Get())
	{
		static const FName SocketCandidates[] = { FName("hand_r"), FName("Hand_R"), FName("hand_R") };
		for (const FName& SocketName : SocketCandidates)
		{
			if (Source->GetSocketByName(SocketName))
			{
				const AActor* SourceOwner = Source->GetOwner();
				const FVector OwnerOffset = SourceOwner ? (GetActorLocation() - SourceOwner->GetActorLocation()) : FVector::ZeroVector;
				return Source->GetSocketLocation(SocketName) + OwnerOffset;
			}
		}
	}

	// Same fallback the player uses when the mesh has no hand socket:
	// slightly in front, to the right and at hand height.
	return GetActorLocation()
		+ GetActorForwardVector() * 55.0f
		+ GetActorRightVector() * 18.0f
		+ FVector(0.0f, 0.0f, 18.0f);
}

void ACloneVisualActor::ApplyMaterial()
{
	UMaterialInterface* BaseMaterial = GetCloneBaseMaterial();
	if (!BaseMaterial)
	{
		return;
	}

	CloneMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
	if (!CloneMaterial)
	{
		return;
	}

	CloneMaterial->SetTextureParameterValue(TEXT("MatrixTexture"), MatrixTarget);
	// Matrix green tint (material falls back to SlateUI if the asset is missing).
	CloneMaterial->SetVectorParameterValue(TEXT("Tint"), FLinearColor(0.15f, 0.95f, 0.3f, 1.0f));

	const int32 MaterialCount = CloneMesh->GetNumMaterials();
	for (int32 Index = 0; Index < MaterialCount; ++Index)
	{
		CloneMesh->SetMaterial(Index, CloneMaterial);
	}
}

void ACloneVisualActor::HandleCanvasUpdate(UCanvas* Canvas, int32 Width, int32 Height)
{
	if (!Canvas)
	{
		return;
	}

	UFont* Font = GEngine ? GEngine->GetSmallFont() : nullptr;
	if (!Font)
	{
		return;
	}

	const float FontScale = GlyphSize / FMath::Max(1.0f, Font->GetMaxCharHeight());

	for (int32 Column = 0; Column < MatrixColumns; ++Column)
	{
		const float Head = ColumnHeads.IsValidIndex(Column) ? ColumnHeads[Column] : 0.0f;
		const int32 HeadRow = FMath::FloorToInt(Head);

		for (int32 Trail = 0; Trail < 10; ++Trail)
		{
			const int32 Row = ((HeadRow - Trail) % MatrixRows + MatrixRows) % MatrixRows;
			const float Alpha = FMath::Clamp(1.0f - Trail / 10.0f, 0.08f, 1.0f);
			const TCHAR Glyph = MatrixGlyphs[FMath::RandRange(0, FCString::Strlen(MatrixGlyphs) - 1)];

			FLinearColor Color = MatrixGreen;
			Color.A = Alpha;
			// Head glyph is brighter (whiter).
			if (Trail == 0)
			{
				Color = FLinearColor(0.85f, 1.0f, 0.9f, 1.0f);
			}

			Canvas->K2_DrawText(Font, FString::Chr(Glyph),
				FVector2D(Column * GlyphSize, Row * GlyphSize),
				FVector2D(FontScale, FontScale), Color, 0.0f, FLinearColor::Transparent,
				FVector2D::ZeroVector, false, false, false, FLinearColor::Black);
		}
	}
}

void ACloneVisualActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	StreamTime += DeltaSeconds;
	UpdateTimer += DeltaSeconds;

	if (UpdateTimer >= 0.1f)
	{
		UpdateTimer = 0.0f;
		for (int32 Index = 0; Index < ColumnHeads.Num(); ++Index)
		{
			ColumnHeads[Index] += ColumnSpeeds[Index] * 0.1f;
			if (ColumnHeads[Index] > MatrixRows + 8)
			{
				ColumnHeads[Index] = FMath::FRandRange(-12.0f, -2.0f);
				ColumnSpeeds[Index] = FMath::FRandRange(3.0f, 8.0f);
			}
		}
		if (MatrixTarget)
		{
			MatrixTarget->UpdateResource();
		}
	}
}
