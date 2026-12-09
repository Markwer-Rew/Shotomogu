#include "AI/TurretEnemy.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effects/TurretAlertIcon.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

ATurretEnemy::ATurretEnemy()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
}

void ATurretEnemy::BeginPlay()
{
	Super::BeginPlay();

	// The blueprint rotates this mesh; find it by name.
	TArray<UActorComponent*> Components;
	GetComponents(Components);
	for (UActorComponent* Component : Components)
	{
		if (Component && Component->GetFName() == FName(TEXT("Gun")))
		{
			GunMesh = Cast<UStaticMeshComponent>(Component);
			break;
		}
	}

	if (GunMesh)
	{
		BaseGunRotation = GunMesh->GetComponentRotation();
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.Owner = this;

	if (UWorld* World = GetWorld())
	{
		AboveIcon = World->SpawnActor<ATurretAlertIcon>(ATurretAlertIcon::StaticClass(), GetActorLocation(), FRotator::ZeroRotator, Params);
		if (AboveIcon)
		{
			AboveIcon->SetIconColor(FLinearColor(8.0f, 5.0f, 0.6f, 1.0f));
			AboveIcon->SetActorHiddenInGame(true);
		}
		ScreenIcon = World->SpawnActor<ATurretAlertIcon>(ATurretAlertIcon::StaticClass(), GetActorLocation(), FRotator::ZeroRotator, Params);
		if (ScreenIcon)
		{
			ScreenIcon->SetIconColor(FLinearColor(10.0f, 7.0f, 0.8f, 1.0f));
			ScreenIcon->SetActorHiddenInGame(true);
		}
	}
}

void ATurretEnemy::EndPlay(const EEndPlayReason::Type EndPlayReason)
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

FVector ATurretEnemy::GetMuzzleLocation() const
{
	if (GunMesh)
	{
		const FVector Head = GunMesh->Bounds.Origin;
		return Head + GunMesh->GetForwardVector() * 50.0f;
	}
	return GetActorLocation() + GetActorForwardVector() * 60.0f + FVector(0.0f, 0.0f, 80.0f);
}

bool ATurretEnemy::CanSeePlayer(APawn* Player) const
{
	UWorld* World = GetWorld();
	if (!World || !Player)
	{
		return false;
	}

	const FVector From = GunMesh ? GunMesh->Bounds.Origin : (GetActorLocation() + FVector(0.0f, 0.0f, 80.0f));
	const FVector To = Player->GetActorLocation() + FVector(0.0f, 0.0f, 60.0f);
	if (FVector::Dist(From, To) > DetectionRange)
	{
		return false;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(TurretSight), false, this);
	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Params) && Hit.bBlockingHit)
	{
		return Hit.GetActor() == Player;
	}
	return true;
}

void ATurretEnemy::Sweep(float DeltaSeconds)
{
	if (GunMesh)
	{
		FRotator Rotation = GunMesh->GetComponentRotation();
		Rotation.Yaw = FRotator::NormalizeAxis(Rotation.Yaw + DeltaSeconds * SweepSpeed);
		Rotation.Pitch = FMath::FixedTurn(Rotation.Pitch, BaseGunRotation.Pitch, DeltaSeconds * FMath::Abs(SweepSpeed));
		GunMesh->SetWorldRotation(Rotation);
	}
}

void ATurretEnemy::AimAt(APawn* Player, float DeltaSeconds)
{
	if (!GunMesh || !Player)
	{
		return;
	}

	const FVector From = GunMesh->Bounds.Origin;
	const FVector To = Player->GetActorLocation() + FVector(0.0f, 0.0f, 60.0f);
	const FRotator Target = (To - From).Rotation();
	const FRotator Current = GunMesh->GetComponentRotation();
	const FRotator Smoothed = FMath::RInterpTo(Current, Target, DeltaSeconds, 8.0f);
	GunMesh->SetWorldRotation(Smoothed);
}

void ATurretEnemy::Fire(APawn* Player)
{
	if (!Player)
	{
		return;
	}

	const FVector Start = GetMuzzleLocation();
	const FVector End = Player->GetActorLocation() + FVector(0.0f, 0.0f, 60.0f);
	const FVector Direction = (End - Start).GetSafeNormal();

	UClass* BulletClass = LoadClass<AActor>(nullptr, TEXT("/Game/Blueprints/BP_TestBullet.BP_TestBullet_C"));
	if (BulletClass)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Params.Owner = this;
		Params.Instigator = GetInstigator();

		if (UWorld* World = GetWorld())
		{
			World->SpawnActor<AActor>(BulletClass, Start + Direction * 90.0f, Direction.Rotation(), Params);
		}
	}
}

void ATurretEnemy::ShowWarningIcons(APawn* Player)
{
	UpdateWarningIcons(Player);
}

void ATurretEnemy::UpdateWarningIcons(APawn* Player)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !Player)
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
		GetActorBounds(false, Origin, Extent);
		const float IconHeight = FMath::Clamp(Extent.Z * 0.9f, 60.0f, 140.0f);

		AboveIcon->SetActorHiddenInGame(false);
		AboveIcon->SetActorLocation(FVector(GetActorLocation().X, GetActorLocation().Y, Origin.Z + Extent.Z + IconHeight * 0.6f));
		AboveIcon->SetActorRotation(CameraRotation);
		AboveIcon->SetActorScale3D(FVector(IconHeight));
	}

	if (!ScreenIcon)
	{
		return;
	}

	const FVector ToTarget = GetActorLocation() + FVector(0.0f, 0.0f, 80.0f) - CameraLocation;
	const bool bInFront = FVector::DotProduct(ToTarget, CameraRotation.Vector()) > 0.0f;

	// Is the turret on screen?
	FVector2D ScreenPosition;
	bool bOnScreen = UGameplayStatics::ProjectWorldToScreen(PC, GetActorLocation() + FVector(0.0f, 0.0f, 80.0f), ScreenPosition, true);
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

	// Place the icon near the screen edge in the direction of the threat.
	const FVector Right = CameraRotation.RotateVector(FVector::RightVector);
	const FVector Up = CameraRotation.RotateVector(FVector::UpVector);
	const FVector Forward = CameraRotation.Vector();

	const float Depth = 180.0f;
	const float HalfHeight = FMath::Tan(FMath::DegreesToRadians(PC->PlayerCameraManager ? PC->PlayerCameraManager->GetFOVAngle() * 0.5f : 45.0f)) * Depth;
	const float Aspect = ViewHeight > 0 ? (static_cast<float>(ViewWidth) / static_cast<float>(ViewHeight)) : 1.6f;
	const float HalfWidth = HalfHeight * Aspect;

	float NX = FVector::DotProduct(ToTarget, Right);
	float NY = FVector::DotProduct(ToTarget, Up);
	const float NZ = FVector::DotProduct(ToTarget, Forward);
	if (NZ < 0.0f)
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

void ATurretEnemy::HideWarningIcons()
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

void ATurretEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const bool bSeen = Player ? CanSeePlayer(Player) : false;
	CooldownTimer = FMath::Max(0.0f, CooldownTimer - DeltaSeconds);

	if (!bSeen)
	{
		if (bWarning)
		{
			bWarning = false;
			HideWarningIcons();
		}

		// Hold the last aim until the player has been out of sight for the full delay.
		const float SearchTime = DeltaSeconds - TargetLockTimeLeft;
		TargetLockTimeLeft = FMath::Max(0.0f, TargetLockTimeLeft - DeltaSeconds);
		if (SearchTime > 0.0f)
		{
			Sweep(SearchTime);
		}
		return;
	}

	TargetLockTimeLeft = TargetLossDelay;
	AimAt(Player, DeltaSeconds);

	if (bWarning)
	{
		WarningTimer -= DeltaSeconds;
		UpdateWarningIcons(Player);

		if (WarningTimer <= 0.0f)
		{
			Fire(Player);
			bWarning = false;
			HideWarningIcons();
			CooldownTimer = FireInterval;
		}
		return;
	}

	if (CooldownTimer <= 0.0f)
	{
		bWarning = true;
		WarningTimer = TelegraphTime;
		ShowWarningIcons(Player);
	}
}
