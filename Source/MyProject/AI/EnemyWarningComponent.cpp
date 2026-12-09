#include "AI/EnemyWarningComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "Effects/TurretAlertIcon.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

UEnemyWarningComponent::UEnemyWarningComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.0f;
}

void UEnemyWarningComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.Owner = Owner;

	AboveIcon = World->SpawnActor<ATurretAlertIcon>(ATurretAlertIcon::StaticClass(), Owner->GetActorLocation(), FRotator::ZeroRotator, Params);
	if (AboveIcon)
	{
		AboveIcon->SetIconColor(FLinearColor(8.0f, 5.0f, 0.6f, 1.0f));
		AboveIcon->SetActorHiddenInGame(true);
	}
	ScreenIcon = World->SpawnActor<ATurretAlertIcon>(ATurretAlertIcon::StaticClass(), Owner->GetActorLocation(), FRotator::ZeroRotator, Params);
	if (ScreenIcon)
	{
		ScreenIcon->SetIconColor(FLinearColor(10.0f, 7.0f, 0.8f, 1.0f));
		ScreenIcon->SetActorHiddenInGame(true);
	}
}

void UEnemyWarningComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AboveIcon)
	{
		AboveIcon->Destroy();
		AboveIcon = nullptr;
	}
	if (ScreenIcon)
	{
		ScreenIcon->Destroy();
		ScreenIcon = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void UEnemyWarningComponent::StartWarning(float Duration)
{
	WarningTimeLeft = FMath::Max(0.1f, Duration);
}

void UEnemyWarningComponent::UpdateIcons(APawn* Player)
{
	AActor* Owner = GetOwner();
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!Owner || !PC || !Player)
	{
		return;
	}

	FVector CameraLocation;
	FRotator CameraRotation;
	PC->GetPlayerViewPoint(CameraLocation, CameraRotation);

	if (AboveIcon)
	{
		FVector Origin;
		FVector Extent;
		Owner->GetActorBounds(false, Origin, Extent);
		const float IconHeight = FMath::Clamp(Extent.Z * 0.9f, 60.0f, 140.0f);

		AboveIcon->SetActorHiddenInGame(false);
		AboveIcon->SetActorLocation(FVector(Owner->GetActorLocation().X, Owner->GetActorLocation().Y, Origin.Z + Extent.Z + IconHeight * 0.6f));
		AboveIcon->SetActorRotation(CameraRotation);
		AboveIcon->SetActorScale3D(FVector(IconHeight));
	}

	if (!ScreenIcon)
	{
		return;
	}

	const FVector Target = Owner->GetActorLocation() + FVector(0.0f, 0.0f, 80.0f);
	const FVector ToTarget = Target - CameraLocation;
	const bool bInFront = FVector::DotProduct(ToTarget, CameraRotation.Vector()) > 0.0f;

	FVector2D ScreenPosition;
	bool bOnScreen = UGameplayStatics::ProjectWorldToScreen(PC, Target, ScreenPosition, true);
	int32 ViewWidth = 1920;
	int32 ViewHeight = 1080;
	PC->GetViewportSize(ViewWidth, ViewHeight);
	if (bOnScreen)
	{
		bOnScreen = bInFront && ScreenPosition.X > ViewWidth * 0.06f && ScreenPosition.X < ViewWidth * 0.94f &&
			ScreenPosition.Y > ViewHeight * 0.06f && ScreenPosition.Y < ViewHeight * 0.94f;
	}

	if (bOnScreen)
	{
		ScreenIcon->SetActorHiddenInGame(true);
		return;
	}

	const FVector Right = CameraRotation.RotateVector(FVector::RightVector);
	const FVector Up = CameraRotation.RotateVector(FVector::UpVector);
	const FVector Forward = CameraRotation.Vector();

	const float Depth = 180.0f;
	const float HalfHeight = FMath::Tan(FMath::DegreesToRadians(PC->PlayerCameraManager ? PC->PlayerCameraManager->GetFOVAngle() * 0.5f : 45.0f)) * Depth;
	const float Aspect = ViewHeight > 0 ? (static_cast<float>(ViewWidth) / static_cast<float>(ViewHeight)) : 1.6f;
	const float HalfWidth = HalfHeight * Aspect;

	float NX = FVector::DotProduct(ToTarget, Right);
	float NY = FVector::DotProduct(ToTarget, Up);
	if (!bInFront)
	{
		NY = 0.0f;
	}
	const float MaxComponent = FMath::Max(FMath::Abs(NX), FMath::Abs(NY));
	if (MaxComponent > KINDA_SMALL_NUMBER)
	{
		NX /= MaxComponent;
		NY /= MaxComponent;
	}
	else
	{
		NX = 1.0f;
		NY = 0.0f;
	}

	const FVector IconLocation = CameraLocation + Forward * Depth + Right * (NX * HalfWidth * 0.82f) + Up * (NY * HalfHeight * 0.82f);
	ScreenIcon->SetActorHiddenInGame(false);
	ScreenIcon->SetActorLocation(IconLocation);
	ScreenIcon->SetActorRotation(CameraRotation);
	ScreenIcon->SetActorScale3D(FVector(HalfHeight * 0.18f));
}

void UEnemyWarningComponent::HideIcons()
{
	if (AboveIcon)
	{
		AboveIcon->SetActorHiddenInGame(true);
	}
	if (ScreenIcon)
	{
		ScreenIcon->SetActorHiddenInGame(true);
	}
}

void UEnemyWarningComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (WarningTimeLeft <= 0.0f)
	{
		HideIcons();
		return;
	}

	WarningTimeLeft -= DeltaTime;
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		HideIcons();
		return;
	}

	UpdateIcons(Player);
	if (WarningTimeLeft <= 0.0f)
	{
		HideIcons();
	}
}
