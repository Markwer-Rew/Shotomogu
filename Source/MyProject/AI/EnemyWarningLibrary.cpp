#include "AI/EnemyWarningLibrary.h"

#include "AI/EnemyWarningComponent.h"

void UEnemyWarningLibrary::ShowAttackWarning(AActor* Enemy, float Duration)
{
	if (!Enemy)
	{
		return;
	}

	UEnemyWarningComponent* Warning = Enemy->FindComponentByClass<UEnemyWarningComponent>();
	if (!Warning)
	{
		Warning = NewObject<UEnemyWarningComponent>(Enemy);
		Warning->RegisterComponent();
	}

	Warning->StartWarning(Duration);
}
