#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MainMenu.generated.h"

class ACameraActor;
class APointLight;
class SWidgetSwitcher;
class SWidget;

UCLASS()
class MYPROJECT_API AMainMenuElevator : public AActor
{
	GENERATED_BODY()

public:
	AMainMenuElevator();
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditInstanceOnly, Category = "Elevator")
	TObjectPtr<ACameraActor> Camera;

	UPROPERTY(EditInstanceOnly, Category = "Elevator")
	TObjectPtr<AActor> Shaft;

	UPROPERTY(EditInstanceOnly, Category = "Elevator")
	TObjectPtr<APointLight> Lamp;

	UPROPERTY(EditInstanceOnly, Category = "Elevator")
	TObjectPtr<AActor> LampGlow;

protected:
	virtual void BeginPlay() override;

private:
	FVector ShaftOrigin;
	float LampIntensity = 0.0f;
	bool bLampLit = true;
};

UCLASS()
class MYPROJECT_API UMasterVolumeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	void SetVolume(float Value);
	float GetVolume() const { return Volume; }
	void Save() const;

private:
	void ApplyToWorld(UWorld* World);
	float Volume = 1.0f;
};

UCLASS()
class MYPROJECT_API AMainMenuController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	TSharedPtr<SWidget> Menu;
	TSharedPtr<SWidgetSwitcher> Pages;
};

UCLASS()
class MYPROJECT_API AMainMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMainMenuGameMode();
};
