#include "Gameplay/GranadeTargetingComponent.h"

#include "Abilities/GameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Components/SkeletalMeshComponent.h"
#include "Effects/GrenadeArcPreviewActor.h"
#include "Effects/GrenadeProjectileActor.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"

namespace
{
	constexpr float GrenadeGravity = -980.0f;
	constexpr float MaxAimRange = 2600.0f;
	constexpr float PreviewPoints = 26.0f;
}

UGranadeTargetingComponent::UGranadeTargetingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.0f;
}

FVector UGranadeTargetingComponent::GetThrowStart() const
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
		+ FVector(0.0f, 0.0f, 35.0f);
}

bool UGranadeTargetingComponent::UpdateAimPoint(FVector& OutPoint) const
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

	const FVector TraceEnd = ViewLocation + ViewRotation.Vector() * MaxAimRange;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(GranadeAim), false, Owner);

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
	if (FromOwner.Size() > MaxAimRange)
	{
		Candidate = Owner->GetActorLocation() + FromOwner.GetSafeNormal() * MaxAimRange;
	}

	OutPoint = Candidate;
	return true;
}

bool UGranadeTargetingComponent::ComputeLaunchVelocity(const FVector& From, const FVector& To, FVector& OutVelocity, float& OutFlightTime) const
{
	const FVector Delta = To - From;
	const float HorizontalDistance = FVector(Delta.X, Delta.Y, 0.0f).Size();
	if (HorizontalDistance < 120.0f)
	{
		return false;
	}

	// Longer throws fly a bit longer so the arc stays readable.
	const float Time = FMath::Clamp(HorizontalDistance / 1500.0f, 0.55f, 1.4f);
	const FVector Gravity(0.0f, 0.0f, GrenadeGravity);
	OutVelocity = (Delta - 0.5f * Gravity * Time * Time) / Time;
	OutFlightTime = Time;
	return true;
}

void UGranadeTargetingComponent::RefreshPreview(const FVector& ViewLocation)
{
	if (!Preview.IsValid())
	{
		return;
	}

	const float Duration = (FlightTime > 0.0f) ? FlightTime : 1.0f;
	const FVector Gravity(0.0f, 0.0f, GrenadeGravity);

	TArray<FVector> Points;
	Points.Reserve(static_cast<int32>(PreviewPoints));
	for (int32 Index = 0; Index <= static_cast<int32>(PreviewPoints); ++Index)
	{
		const float T = Duration * (static_cast<float>(Index) / PreviewPoints);
		Points.Add(ThrowStart + LaunchVelocity * T + 0.5f * Gravity * T * T);
	}

	Preview->SetActorHiddenInGame(!bHasAim);
	if (bHasAim)
	{
		Preview->UpdateArc(Points, ViewLocation);
	}
}

void UGranadeTargetingComponent::BeginGranade(TSubclassOf<UGameplayAbility> InAbilityClass)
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
		CancelGranade();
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

void UGranadeTargetingComponent::ApplyCooldown()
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

void UGranadeTargetingComponent::ConfirmGranade()
{
	if (!bAiming || !bHasAim)
	{
		return;
	}

	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		CancelGranade();
		return;
	}

	bAiming = false;

	if (AGrenadeArcPreviewActor* ExistingPreview = Preview.Get())
	{
		ExistingPreview->Destroy();
	}
	Preview = nullptr;

	ApplyCooldown();

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.Owner = Owner;
	SpawnParams.Instigator = Cast<APawn>(Owner);

	const FVector SpawnLocation = GetThrowStart();
	const FRotator SpawnRotation = LaunchVelocity.Rotation();
	if (AGrenadeProjectileActor* Grenade = World->SpawnActor<AGrenadeProjectileActor>(AGrenadeProjectileActor::StaticClass(), SpawnLocation, SpawnRotation, SpawnParams))
	{
		Grenade->Launch(LaunchVelocity, true, FlightTime + 0.6f);
	}

	DestroyComponent();
}

void UGranadeTargetingComponent::CancelGranade()
{
	bAiming = false;
	if (AGrenadeArcPreviewActor* ExistingPreview = Preview.Get())
	{
		ExistingPreview->Destroy();
	}
	Preview = nullptr;
	DestroyComponent();
}

void UGranadeTargetingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bAiming)
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		CancelGranade();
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
			ConfirmGranade();
			return;
		}
		bWasMouseDown = bMouseDown;
	}
}

void UGranadeTargetingComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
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
