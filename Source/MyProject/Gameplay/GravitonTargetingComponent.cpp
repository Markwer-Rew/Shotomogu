#include "Gameplay/GravitonTargetingComponent.h"

#include "Abilities/GameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Components/SkeletalMeshComponent.h"
#include "Effects/GravitonBlastActor.h"
#include "Effects/GrenadeArcPreviewActor.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/ProjectileMovementComponent.h"

namespace
{
	constexpr float GravitonGravity = -980.0f;
	constexpr float GravitonAimRange = 3000.0f;
	constexpr float GravitonPreviewPoints = 28.0f;
	const FLinearColor GravitonArcColor(2.4f, 0.75f, 7.0f, 1.0f);
}

UGravitonTargetingComponent::UGravitonTargetingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.0f;
}

FVector UGravitonTargetingComponent::GetThrowStart() const
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return FVector::ZeroVector;
	}

	if (const ACharacter* Character = Cast<ACharacter>(Owner))
	{
		if (const USkeletalMeshComponent* MeshComponent = Character->GetMesh())
		{
			static const FName HandSocket(TEXT("hand_r"));
			if (MeshComponent->DoesSocketExist(HandSocket))
			{
				return MeshComponent->GetSocketLocation(HandSocket);
			}
		}
	}

	return Owner->GetActorLocation()
		+ Owner->GetActorForwardVector() * 55.0f
		+ Owner->GetActorRightVector() * 18.0f
		+ FVector(0.0f, 0.0f, 18.0f);
}

bool UGravitonTargetingComponent::UpdateAimPoint(FVector& OutPoint) const
{
	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return false;
	}

	FVector ViewLocation = Owner->GetActorLocation();
	FRotator ViewRotation = Owner->GetActorRotation();
	if (const APlayerController* PC = PlayerController.Get())
	{
		PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}

	const FVector TraceEnd = ViewLocation + ViewRotation.Vector() * GravitonAimRange;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(GravitonAim), false, Owner);

	FHitResult Hit;
	FVector Candidate = FVector::ZeroVector;
	bool bFound = false;

	if (World->LineTraceSingleByChannel(Hit, ViewLocation, TraceEnd, ECC_Visibility, QueryParams) && Hit.bBlockingHit)
	{
		Candidate = Hit.ImpactPoint;
		bFound = true;
	}
	else
	{
		const FVector DownStart = TraceEnd + FVector(0.0f, 0.0f, 300.0f);
		const FVector DownEnd = TraceEnd - FVector(0.0f, 0.0f, 2000.0f);
		FHitResult FloorHit;
		if (World->LineTraceSingleByChannel(FloorHit, DownStart, DownEnd, ECC_Visibility, QueryParams) && FloorHit.bBlockingHit)
		{
			Candidate = FloorHit.ImpactPoint;
			bFound = true;
		}
	}

	if (!bFound)
	{
		return false;
	}

	const FVector FromOwner = Candidate - Owner->GetActorLocation();
	if (FromOwner.Size() > GravitonAimRange)
	{
		Candidate = Owner->GetActorLocation() + FromOwner.GetSafeNormal() * GravitonAimRange;
	}

	OutPoint = Candidate;
	return true;
}

bool UGravitonTargetingComponent::ComputeLaunchVelocity(const FVector& From, const FVector& To, FVector& OutVelocity, float& OutFlightTime) const
{
	const FVector Delta = To - From;
	const float HorizontalDistance = FVector(Delta.X, Delta.Y, 0.0f).Size();
	if (HorizontalDistance < 140.0f)
	{
		return false;
	}

	const float Time = FMath::Clamp(HorizontalDistance / 1450.0f, 0.6f, 1.5f);
	const FVector Gravity(0.0f, 0.0f, GravitonGravity);
	OutVelocity = (Delta - 0.5f * Gravity * Time * Time) / Time;
	OutFlightTime = Time;
	return true;
}

void UGravitonTargetingComponent::RefreshPreview(const FVector& ViewLocation)
{
	if (!Preview.IsValid())
	{
		return;
	}

	const float Duration = (FlightTime > 0.0f) ? FlightTime : 1.0f;
	const FVector Gravity(0.0f, 0.0f, GravitonGravity);

	TArray<FVector> Points;
	Points.Reserve(static_cast<int32>(GravitonPreviewPoints));
	for (int32 Index = 0; Index <= static_cast<int32>(GravitonPreviewPoints); ++Index)
	{
		const float T = Duration * (static_cast<float>(Index) / GravitonPreviewPoints);
		Points.Add(ThrowStart + LaunchVelocity * T + 0.5f * Gravity * T * T);
	}

	Preview->SetActorHiddenInGame(!bHasAim);
	if (bHasAim)
	{
		Preview->UpdateArc(Points, ViewLocation);
	}
}

void UGravitonTargetingComponent::BeginGraviton(TSubclassOf<UGameplayAbility> InAbilityClass)
{
	AbilityClass = InAbilityClass;
	bAiming = false;
	bHasAim = false;

	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return;
	}

	if (APlayerController* PC = Cast<APlayerController>(Owner->GetInstigatorController()))
	{
		PlayerController = PC;
	}
	else if (const APawn* Pawn = Cast<APawn>(Owner))
	{
		PlayerController = Cast<APlayerController>(Pawn->GetController());
	}

	if (APlayerController* PC = PlayerController.Get())
	{
		bWasMouseDown = PC->IsInputKeyDown(EKeys::LeftMouseButton);
	}

	bHasAim = UpdateAimPoint(AimPoint);
	ThrowStart = GetThrowStart();
	if (!bHasAim || !ComputeLaunchVelocity(ThrowStart, AimPoint, LaunchVelocity, FlightTime))
	{
		CancelGraviton();
		return;
	}

	FVector ViewLocation = Owner->GetActorLocation();
	FRotator ViewRotation = Owner->GetActorRotation();
	if (APlayerController* PC = PlayerController.Get())
	{
		PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.Owner = Owner;
	if (AGrenadeArcPreviewActor* NewPreview = World->SpawnActor<AGrenadeArcPreviewActor>(AGrenadeArcPreviewActor::StaticClass(), ThrowStart, FRotator::ZeroRotator, SpawnParams))
	{
		NewPreview->SetArcTint(GravitonArcColor);
		Preview = NewPreview;
	}

	bAiming = true;
	RefreshPreview(ViewLocation);

	if (IAbilitySystemInterface* AbilityInterface = Cast<IAbilitySystemInterface>(Owner))
	{
		if (UAbilitySystemComponent* ASC = AbilityInterface->GetAbilitySystemComponent())
		{
			ASC->AddLooseGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("State.AbilityTargeting"), false));
		}
	}
}

void UGravitonTargetingComponent::ApplyCooldown()
{
	AActor* Owner = GetOwner();
	if (!Owner || !AbilityClass)
	{
		return;
	}

	UGameplayAbility* AbilityCDO = AbilityClass->GetDefaultObject<UGameplayAbility>();
	if (!AbilityCDO)
	{
		return;
	}

	TSubclassOf<UGameplayEffect> CooldownClass;
	if (FClassProperty* CooldownProperty = FindFProperty<FClassProperty>(UGameplayAbility::StaticClass(), TEXT("CooldownGameplayEffectClass")))
	{
		CooldownClass = Cast<UClass>(CooldownProperty->GetObjectPropertyValue_InContainer(AbilityCDO));
	}
	if (!CooldownClass)
	{
		return;
	}

	if (IAbilitySystemInterface* AbilityInterface = Cast<IAbilitySystemInterface>(Owner))
	{
		if (UAbilitySystemComponent* ASC = AbilityInterface->GetAbilitySystemComponent())
		{
			FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
			FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(CooldownClass, 1.0f, Context);
			if (Spec.IsValid())
			{
				ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data);
			}
		}
	}
}

void UGravitonTargetingComponent::ConfirmGraviton()
{
	if (!bAiming || !bHasAim)
	{
		return;
	}

	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		CancelGraviton();
		return;
	}

	bAiming = false;

	if (AGrenadeArcPreviewActor* ExistingPreview = Preview.Get())
	{
		ExistingPreview->Destroy();
	}
	Preview = nullptr;

	ApplyCooldown();

	// Spawn the gravity projectile and send it along the previewed arc.
	UClass* ProjectileClass = LoadClass<AActor>(nullptr, TEXT("/Game/Blueprints/Weapons/BP_GravitonProjectile.BP_GravitonProjectile_C"));
	// Spawn just outside the capsule so the projectile does not hit the thrower.
	const FVector SpawnLocation = GetThrowStart() + LaunchVelocity.GetSafeNormal() * 80.0f;
	const FRotator SpawnRotation = LaunchVelocity.Rotation();

	FVector ProjectileVelocity = LaunchVelocity;
	float ProjectileFlightTime = FlightTime;
	ComputeLaunchVelocity(SpawnLocation, AimPoint, ProjectileVelocity, ProjectileFlightTime);

	AActor* SpawnedProjectile = nullptr;
	if (ProjectileClass)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		SpawnParams.Owner = Owner;
		SpawnParams.Instigator = Cast<APawn>(Owner);

		if (AActor* Projectile = World->SpawnActor<AActor>(ProjectileClass, SpawnLocation, SpawnRotation, SpawnParams))
		{
			SpawnedProjectile = Projectile;
			if (UProjectileMovementComponent* Movement = Projectile->FindComponentByClass<UProjectileMovementComponent>())
			{
				Movement->Velocity = ProjectileVelocity;
				Movement->ProjectileGravityScale = 1.0f;
				Movement->bRotationFollowsVelocity = true;
				Movement->bSweepCollision = true;
				Movement->Activate(true);
			}

		}
	}

	// Semi-transparent particle burst at the landing point, timed with the flight.
	FActorSpawnParameters BlastParams;
	BlastParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	BlastParams.Owner = Owner;
	if (AGravitonBlastActor* Blast = World->SpawnActor<AGravitonBlastActor>(AGravitonBlastActor::StaticClass(), AimPoint, FRotator::ZeroRotator, BlastParams))
	{
		Blast->SetTargetActor(SpawnedProjectile);
		Blast->Init(320.0f, 0.85f, ProjectileFlightTime);
	}

	DestroyComponent();
}

void UGravitonTargetingComponent::CancelGraviton()
{
	bAiming = false;
	if (AGrenadeArcPreviewActor* ExistingPreview = Preview.Get())
	{
		ExistingPreview->Destroy();
	}
	Preview = nullptr;
	DestroyComponent();
}

void UGravitonTargetingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bAiming)
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		CancelGraviton();
		return;
	}

	FVector ViewLocation = Owner->GetActorLocation();
	FRotator ViewRotation = Owner->GetActorRotation();
	if (APlayerController* PC = PlayerController.Get())
	{
		PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}

	FVector NewPoint;
	bHasAim = UpdateAimPoint(NewPoint);
	ThrowStart = GetThrowStart();
	if (bHasAim)
	{
		AimPoint = NewPoint;
		bHasAim = ComputeLaunchVelocity(ThrowStart, AimPoint, LaunchVelocity, FlightTime);
	}

	RefreshPreview(ViewLocation);

	if (APlayerController* PC = PlayerController.Get())
	{
		const bool bMouseDown = PC->IsInputKeyDown(EKeys::LeftMouseButton);
		if (bMouseDown && !bWasMouseDown && bHasAim)
		{
			ConfirmGraviton();
			return;
		}
		bWasMouseDown = bMouseDown;
	}
}

void UGravitonTargetingComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AActor* Owner = GetOwner())
	{
		if (IAbilitySystemInterface* AbilityInterface = Cast<IAbilitySystemInterface>(Owner))
		{
			if (UAbilitySystemComponent* ASC = AbilityInterface->GetAbilitySystemComponent())
			{
				ASC->RemoveLooseGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("State.AbilityTargeting"), false));
			}
		}
	}

	if (AGrenadeArcPreviewActor* ExistingPreview = Preview.Get())
	{
		ExistingPreview->Destroy();
	}
	Preview = nullptr;
	Super::EndPlay(EndPlayReason);
}
