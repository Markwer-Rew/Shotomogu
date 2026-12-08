#include "Gameplay/HookTargetingComponent.h"

#include "Abilities/GameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Components/SkeletalMeshComponent.h"
#include "Effects/ElectroRingActor.h"
#include "Effects/HookRopeActor.h"
#include "Gameplay/HookPullComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"

UHookTargetingComponent::UHookTargetingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.0f;
}

FVector UHookTargetingComponent::GetHandLocation() const
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return FVector::ZeroVector;
	}

	if (const ACharacter* Character = Cast<ACharacter>(Owner))
	{
		if (const USkeletalMeshComponent* Mesh = Character->GetMesh())
		{
			static const FName HandSocket(TEXT("hand_r"));
			if (Mesh->DoesSocketExist(HandSocket))
			{
				return Mesh->GetSocketLocation(HandSocket);
			}
		}
	}

	return Owner->GetActorLocation() + Owner->GetActorForwardVector() * 40.0f;
}

bool UHookTargetingComponent::UpdateAimPoint(FVector& OutPoint) const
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

	const FVector TraceEnd = ViewLocation + ViewRotation.Vector() * 3200.0f;
	FHitResult Hit;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(HookPreview), false, Owner);
	if (World->LineTraceSingleByChannel(Hit, ViewLocation, TraceEnd, ECC_Visibility, QueryParams) && Hit.bBlockingHit)
	{
		OutPoint = Hit.ImpactPoint;
		return true;
	}

	return false;
}

void UHookTargetingComponent::BeginHook(TSubclassOf<UGameplayAbility> InAbilityClass)
{
	AbilityClass = InAbilityClass;
	bPreviewing = false;
	bPulling = false;
	CleanupPreview();

	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return;
	}

	FVector ViewLocation = Owner->GetActorLocation();
	FRotator ViewRotation = Owner->GetActorRotation();
	if (APlayerController* PC = Cast<APlayerController>(Owner->GetInstigatorController()))
	{
		PlayerController = PC;
		PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
		bWasMouseDown = PC->IsInputKeyDown(EKeys::LeftMouseButton);
	}
	else if (const APawn* Pawn = Cast<APawn>(Owner))
	{
		if (APlayerController* PawnPC = Cast<APlayerController>(Pawn->GetController()))
		{
			PlayerController = PawnPC;
			PawnPC->GetPlayerViewPoint(ViewLocation, ViewRotation);
			bWasMouseDown = PawnPC->IsInputKeyDown(EKeys::LeftMouseButton);
		}
	}

	bHasTarget = UpdateAimPoint(TargetPoint);
	if (!bHasTarget)
	{
		TargetPoint = GetHandLocation();
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.Owner = Owner;

	if (AHookRopeActor* NewRope = World->SpawnActor<AHookRopeActor>(AHookRopeActor::StaticClass(), GetHandLocation(), FRotator::ZeroRotator, SpawnParams))
	{
		Rope = NewRope;
		NewRope->SetPoints(GetHandLocation(), TargetPoint);
		NewRope->SetActorHiddenInGame(!bHasTarget);
	}

	if (AElectroRingActor* NewMarker = World->SpawnActor<AElectroRingActor>(AElectroRingActor::StaticClass(), TargetPoint, FRotator::ZeroRotator, SpawnParams))
	{
		NewMarker->Init(55.0f, 9999.0f, false, FLinearColor(0.2f, 1.2f, 4.0f, 0.9f));
		NewMarker->SetActorHiddenInGame(!bHasTarget);
		Marker = NewMarker;
	}

	bPreviewing = true;
	if (IAbilitySystemInterface* AbilityInterface = Cast<IAbilitySystemInterface>(Owner))
	{
		if (UAbilitySystemComponent* ASC = AbilityInterface->GetAbilitySystemComponent())
		{
			ASC->AddLooseGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("State.AbilityTargeting"), false));
		}
	}

}

void UHookTargetingComponent::ConfirmHook()
{
	if (bPreviewing && bHasTarget)
	{
		StartPull();
	}
}

void UHookTargetingComponent::StartPull()
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		CancelHook();
		return;
	}

	bPreviewing = false;

	if (AElectroRingActor* ExistingMarker = Marker.Get())
	{
		ExistingMarker->Destroy();
	}
	Marker = nullptr;

	// Cooldown starts only after confirmation.
	if (AbilityClass)
	{
		if (UGameplayAbility* AbilityCDO = AbilityClass->GetDefaultObject<UGameplayAbility>())
		{
			TSubclassOf<UGameplayEffect> CooldownClass;
			if (FClassProperty* CooldownProperty = FindFProperty<FClassProperty>(UGameplayAbility::StaticClass(), TEXT("CooldownGameplayEffectClass")))
			{
				CooldownClass = Cast<UClass>(CooldownProperty->GetObjectPropertyValue_InContainer(AbilityCDO));
			}
			if (CooldownClass)
			{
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
		}
	}

	if (ACharacter* Character = Cast<ACharacter>(Owner))
	{
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->SetMovementMode(MOVE_Flying);
			Movement->Velocity = FVector::ZeroVector;
		}
	}

	UHookPullComponent* PullComponent = Owner->FindComponentByClass<UHookPullComponent>();
	if (!PullComponent)
	{
		PullComponent = NewObject<UHookPullComponent>(Owner);
		PullComponent->RegisterComponent();
	}
	PullComponent->StartPull(TargetPoint, 3200.0f, 60.0f, 4.0f);

	bPulling = true;
}

void UHookTargetingComponent::CleanupPreview()
{
	if (AHookRopeActor* ExistingRope = Rope.Get())
	{
		ExistingRope->Destroy();
	}
	Rope = nullptr;

	if (AElectroRingActor* ExistingMarker = Marker.Get())
	{
		ExistingMarker->Destroy();
	}
	Marker = nullptr;
}

void UHookTargetingComponent::CancelHook()
{
	bPreviewing = false;
	bPulling = false;
	CleanupPreview();
	DestroyComponent();
}

void UHookTargetingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		CancelHook();
		return;
	}

	if (bPreviewing)
	{
		// Track the aim in real time.
		FVector NewPoint;
		bHasTarget = UpdateAimPoint(NewPoint);
		if (bHasTarget)
		{
			TargetPoint = NewPoint;
		}

		if (AHookRopeActor* ExistingRope = Rope.Get())
		{
			ExistingRope->SetActorHiddenInGame(!bHasTarget);
			if (bHasTarget)
			{
				ExistingRope->SetPoints(GetHandLocation(), TargetPoint);
			}
		}
		if (AElectroRingActor* ExistingMarker = Marker.Get())
		{
			ExistingMarker->SetActorHiddenInGame(!bHasTarget);
			if (bHasTarget)
			{
				ExistingMarker->SetActorLocation(TargetPoint);
			}
		}

		if (APlayerController* PC = PlayerController.Get())
		{
			const bool bMouseDown = PC->IsInputKeyDown(EKeys::LeftMouseButton);
			if (bMouseDown && !bWasMouseDown && bHasTarget)
			{
				StartPull();
				return;
			}
			bWasMouseDown = bMouseDown;
		}
	}

	if (bPulling)
	{
		if (AHookRopeActor* ExistingRope = Rope.Get())
		{
			ExistingRope->SetPoints(GetHandLocation(), TargetPoint);
		}

		// The pull component destroys itself when the player arrives.
		if (!Owner->FindComponentByClass<UHookPullComponent>())
		{
			bPulling = false;
			CleanupPreview();
			DestroyComponent();
		}
	}
}

void UHookTargetingComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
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

	CleanupPreview();
	Super::EndPlay(EndPlayReason);
}
