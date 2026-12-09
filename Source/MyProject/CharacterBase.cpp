// Fill out your copyright notice in the Description page of Project Settings.


#include "CharacterBase.h"

#include "AtributeSets/BasicAttributeSet.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"

// Sets default values
ACharacterBase::ACharacterBase()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// Add the ability system component
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(ASCReplicationMode);
	
	// Add basic attribute set
	BasicAttributeSet = CreateDefaultSubobject<UBasicAttributeSet>(TEXT("BasicAttributeSet"));
}

// Called when the game starts or when spawned
void ACharacterBase::BeginPlay()
{
	Super::BeginPlay();
}

// Called every frame
void ACharacterBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void ACharacterBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

void ACharacterBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this,this);
	}
}

void ACharacterBase::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this,this);
	}
}

UAbilitySystemComponent* ACharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ACharacterBase::BeginMinibotInteraction(USceneComponent* StandingPoint)
{
	ConsumeMovementInputVector();
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->StopMovementImmediately();

	const AActor* Bot = StandingPoint ? StandingPoint->GetOwner() : nullptr;
	AController* PlayerController = GetController();
	if (!Bot || !PlayerController || MinibotReturnPose.IsSet())
	{
		return;
	}

	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const FVector Feet = StandingPoint->GetComponentLocation();
	const FVector SearchHeight(0.0, 0.0, HalfHeight);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(MinibotStandingFloor), false, this);
	Query.AddIgnoredActor(Bot);

	FHitResult Floor;
	if (!GetWorld()->LineTraceSingleByProfile(Floor, Feet + SearchHeight, Feet - SearchHeight, Capsule->GetCollisionProfileName(), Query)
		|| !Movement->IsWalkable(Floor))
	{
		return;
	}

	const FVector StandingLocation = Floor.ImpactPoint + FVector(0.0, 0.0, HalfHeight + UCharacterMovementComponent::MIN_FLOOR_DIST);
	const FVector ToBot = Bot->GetActorLocation() - StandingLocation;
	const FRotator Facing(0.0, ToBot.Rotation().Yaw, 0.0);
	const FMinibotReturnPose ReturnPose{GetActorTransform(), PlayerController->GetControlRotation()};
	if (TeleportTo(StandingLocation, Facing))
	{
		MinibotReturnPose = ReturnPose;
		FRotator ControlRotation = ReturnPose.ControlRotation;
		ControlRotation.Yaw = Facing.Yaw;
		PlayerController->SetControlRotation(ControlRotation);
	}
}

void ACharacterBase::EndMinibotInteraction()
{
	if (!MinibotReturnPose.IsSet())
	{
		return;
	}

	const FMinibotReturnPose ReturnPose = MinibotReturnPose.GetValue();
	MinibotReturnPose.Reset();
	// If the old spot has become blocked, keep the current safe position.
	TeleportTo(ReturnPose.ActorTransform.GetLocation(), ReturnPose.ActorTransform.Rotator());
	if (AController* PlayerController = GetController())
	{
		PlayerController->SetControlRotation(ReturnPose.ControlRotation);
	}
}
