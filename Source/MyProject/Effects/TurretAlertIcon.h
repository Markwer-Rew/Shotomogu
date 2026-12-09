#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TurretAlertIcon.generated.h"

class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

/** Simple procedural "!" used as a turret warning (world or screen edge). */
UCLASS()
class MYPROJECT_API ATurretAlertIcon : public AActor
{
	GENERATED_BODY()

public:
	ATurretAlertIcon();

	void SetIconColor(const FLinearColor& InColor);

protected:
	virtual void BeginPlay() override;

private:
	void BuildIcon();

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> Mesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Material;

	FLinearColor IconColor = FLinearColor(8.0f, 6.0f, 0.8f, 1.0f);
	bool bBuilt = false;
};
