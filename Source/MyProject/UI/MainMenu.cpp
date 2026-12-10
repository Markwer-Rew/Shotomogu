#include "UI/MainMenu.h"

#include "AudioDevice.h"
#include "Brushes/SlateColorBrush.h"
#include "Camera/CameraActor.h"
#include "Components/PointLightComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/PointLight.h"
#include "EngineUtils.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/ConfigCacheIni.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "ShotomoguMainMenu"

namespace
{
	constexpr TCHAR VolumeSection[] = TEXT("Shotomogu.Audio");
	const FLinearColor Ink(0.018f, 0.028f, 0.048f);
	const FLinearColor Paper(0.91f, 0.94f, 1.0f);
	const FLinearColor Muted(0.45f, 0.58f, 0.69f);
	const FLinearColor Amber(1.0f, 0.64f, 0.24f);
	const FLinearColor Cyan(0.25f, 0.87f, 0.94f);

	TSharedRef<STextBlock> Label(FText Text, int32 Size, FLinearColor Color, bool bBold = false)
	{
		return SNew(STextBlock)
			.Text(Text)
			.Font(FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size))
			.ColorAndOpacity(Color);
	}

	TSharedRef<SWidget> MenuButton(FText Text, FOnClicked Action, bool bPrimary = false)
	{
		static const FButtonStyle Primary = FButtonStyle()
			.SetNormal(FSlateColorBrush(Cyan))
			.SetHovered(FSlateColorBrush(FLinearColor(0.55f, 0.96f, 1.0f)))
			.SetPressed(FSlateColorBrush(FLinearColor(0.16f, 0.66f, 0.73f)));
		static const FButtonStyle Secondary = FButtonStyle()
			.SetNormal(FSlateColorBrush(FLinearColor(0.035f, 0.073f, 0.10f)))
			.SetHovered(FSlateColorBrush(FLinearColor(0.085f, 0.19f, 0.24f)))
			.SetPressed(FSlateColorBrush(FLinearColor(0.055f, 0.12f, 0.16f)));
		return SNew(SBox).WidthOverride(226).HeightOverride(52)
		[
			SNew(SButton)
			.ButtonStyle(bPrimary ? &Primary : &Secondary)
			.ContentPadding(FMargin(18, 5))
			.OnClicked(Action)
			[
				Label(Text, 20, bPrimary ? Ink : Paper, true)
			]
		];
	}
}

AMainMenuElevator::AMainMenuElevator()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Cabin")));
	PrimaryActorTick.bCanEverTick = true;
}

void AMainMenuElevator::BeginPlay()
{
	Super::BeginPlay();
	ShaftOrigin = Shaft ? Shaft->GetActorLocation() : FVector::ZeroVector;
	LampIntensity = Lamp ? Lamp->GetLightComponent()->Intensity : 0.0f;
}

void AMainMenuElevator::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Time = GetWorld()->GetTimeSeconds();
	if (Shaft)
	{
		Shaft->SetActorLocation(ShaftOrigin + FVector(0, 0, FMath::Fmod(Time * 160.0, 240.0)));
	}

	const double Cycle = FMath::Fmod(Time, 4.7);
	const bool bLit = Cycle > 0.24 && (Cycle < 0.42 || Cycle > 0.79);
	if (bLit == bLampLit)
	{
		return;
	}
	bLampLit = bLit;
	if (Lamp)
	{
		Lamp->GetLightComponent()->SetIntensity(LampIntensity * (bLit ? 1.0f : 0.05f));
	}
	if (LampGlow)
	{
		LampGlow->SetActorHiddenInGame(!bLit);
	}
}

AMainMenuGameMode::AMainMenuGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = AMainMenuController::StaticClass();
}

void UMasterVolumeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	GConfig->GetFloat(VolumeSection, TEXT("MasterVolume"), Volume, GGameUserSettingsIni);
	Volume = FMath::Clamp(Volume, 0.0f, 1.0f);
	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UMasterVolumeSubsystem::ApplyToWorld);
}

void UMasterVolumeSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
	Super::Deinitialize();
}

void UMasterVolumeSubsystem::ApplyToWorld(UWorld* World)
{
	if (World && World->GetGameInstance() == GetGameInstance())
	{
		if (FAudioDeviceHandle Audio = World->GetAudioDevice(); Audio.IsValid())
		{
			Audio->SetTransientPrimaryVolume(Volume);
		}
	}
}

void UMasterVolumeSubsystem::SetVolume(float Value)
{
	Volume = FMath::Clamp(Value, 0.0f, 1.0f);
	ApplyToWorld(GetWorld());
}

void UMasterVolumeSubsystem::Save() const
{
	GConfig->SetFloat(VolumeSection, TEXT("MasterVolume"), Volume, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void AMainMenuController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController() || !GetWorld()->GetGameViewport())
	{
		return;
	}
	for (TActorIterator<AMainMenuElevator> It(GetWorld()); It; ++It)
	{
		if (It->Camera)
		{
			SetViewTarget(It->Camera);
			break;
		}
	}
	UMasterVolumeSubsystem* Volume = GetGameInstance()->GetSubsystem<UMasterVolumeSubsystem>();
	Volume->SetVolume(Volume->GetVolume());

	auto OpenMap = [this](const TCHAR* Map)
	{
		return FOnClicked::CreateWeakLambda(this, [this, Map]
		{
			// The viewport survives OpenLevel, so undo the menu's mouse capture mode before travelling.
			bShowMouseCursor = false;
			FInputModeGameOnly GameInput;
			GameInput.SetConsumeCaptureMouseDown(false);
			SetInputMode(GameInput);
			GetWorld()->GetGameViewport()->SetHideCursorDuringCapture(true);
			UGameplayStatics::OpenLevel(this, FName(Map));
			return FReply::Handled();
		});
	};
	auto ShowPage = [this, Volume](int32 Page)
	{
		return FOnClicked::CreateWeakLambda(this, [this, Volume, Page]
		{
			if (Page == 0)
			{
				Volume->Save();
			}
			Pages->SetActiveWidgetIndex(Page);
			return FReply::Handled();
		});
	};
	UGameUserSettings* Graphics = UGameUserSettings::GetGameUserSettings();
	auto Setting = [this, Graphics](auto Change)
	{
		return FOnClicked::CreateWeakLambda(this, [Graphics, Change]
		{
			Change(*Graphics);
			Graphics->ApplySettings(false);
			return FReply::Handled();
		});
	};
	auto SettingRow = [](FText Name, TAttribute<FText> Value, FOnClicked Action)
	{
		return SNew(SButton).OnClicked(Action).ContentPadding(FMargin(14, 10))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1)
			[ Label(Name, 18, Paper) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(10, 0, 0, 0)
			[ SNew(STextBlock).Text(Value).ColorAndOpacity(Cyan)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 17)) ]
		];
	};

	Menu = SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(1280).HeightOverride(720)
				[
					SNew(SOverlay)
					+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(60, 0, 0, 0)
					[
						SNew(SBox).WidthOverride(518)
						[
							SNew(SBorder).Padding(FMargin(27, 24))
							.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
							.BorderBackgroundColor(FLinearColor(Ink.R, Ink.G, Ink.B, 0.94f))
							[
								SAssignNew(Pages, SWidgetSwitcher)
								+ SWidgetSwitcher::Slot()
								[
									SNew(SVerticalBox)
									+ SVerticalBox::Slot().AutoHeight()
									[ Label(LOCTEXT("Deck", "S H A F T   /   0 1"), 15, Cyan, true) ]
									+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 20)
									[ Label(LOCTEXT("Title", "Shotomogu.AI"), 52, Paper, true) ]
									+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
									[
										SNew(SHorizontalBox)
										+ SHorizontalBox::Slot().AutoWidth()
										[ MenuButton(LOCTEXT("Tutor", "Tutor"), OpenMap(TEXT("/Game/Blueprints/AI/Levels/Level_Tutorial"))) ]
										+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12, 0, 0, 0)
										[ Label(LOCTEXT("TutorNote", "обязательно пройдите"), 15, Amber) ]
									]
									+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(14, 0, 0, 8)
									[ MenuButton(LOCTEXT("Play", "Play"), OpenMap(TEXT("/Game/Blueprints/AI/Levels/Level_1")), true) ]
									+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(28, 0, 0, 8)
									[ MenuButton(LOCTEXT("Setting", "Setting"), ShowPage(1)) ]
									+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(42, 0, 0, 0)
									[
										MenuButton(LOCTEXT("Exit", "Exit"), FOnClicked::CreateWeakLambda(this, [this]
										{
											UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
											return FReply::Handled();
										}))
									]
								]
								+ SWidgetSwitcher::Slot()
								[
									SNew(SVerticalBox)
									+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 20)
									[ Label(LOCTEXT("SettingsTitle", "Настройки"), 40, Paper, true) ]
									+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
									[
										SettingRow(LOCTEXT("Quality", "Качество графики"),
											TAttribute<FText>::CreateLambda([Graphics]
											{
												const FText Names[] = { LOCTEXT("Low", "Низкое"), LOCTEXT("Medium", "Среднее"),
													LOCTEXT("High", "Высокое"), LOCTEXT("Epic", "Эпическое"), LOCTEXT("Cinematic", "Кино") };
												const int32 Quality = Graphics->GetOverallScalabilityLevel();
												return Quality == INDEX_NONE ? LOCTEXT("Custom", "Свое") : Names[FMath::Clamp(Quality, 0, 4)];
											}), Setting([](UGameUserSettings& Settings)
											{
												Settings.SetOverallScalabilityLevel((Settings.GetOverallScalabilityLevel() + 1) % 4);
											}))
									]
									+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
									[
										SettingRow(LOCTEXT("Screen", "Режим экрана"),
											TAttribute<FText>::CreateLambda([Graphics]
											{
												return Graphics->GetFullscreenMode() == EWindowMode::Windowed
													? LOCTEXT("Windowed", "Оконный") : LOCTEXT("Fullscreen", "На весь экран");
											}), Setting([](UGameUserSettings& Settings)
											{
												Settings.SetFullscreenMode(Settings.GetFullscreenMode() == EWindowMode::Windowed
													? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
											}))
									]
									+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 18)
									[
										SettingRow(LOCTEXT("VSync", "Вертикальная синхр."),
											TAttribute<FText>::CreateLambda([Graphics]
											{
												return Graphics->IsVSyncEnabled() ? LOCTEXT("On", "Вкл.") : LOCTEXT("Off", "Выкл.");
											}), Setting([](UGameUserSettings& Settings)
											{
												Settings.SetVSyncEnabled(!Settings.IsVSyncEnabled());
											}))
									]
									+ SVerticalBox::Slot().AutoHeight()
									[
										SNew(SHorizontalBox)
										+ SHorizontalBox::Slot().FillWidth(1)
										[ Label(LOCTEXT("Volume", "Общая громкость"), 18, Paper) ]
										+ SHorizontalBox::Slot().AutoWidth()
										[
											SNew(STextBlock).ColorAndOpacity(Cyan).Text_Lambda([Volume]
											{
												return FText::Format(LOCTEXT("VolumePercent", "{0}%"), FMath::RoundToInt(Volume->GetVolume() * 100.0f));
											})
										]
									]
									+ SVerticalBox::Slot().AutoHeight().Padding(0, 7, 0, 18)
									[
										SNew(SSlider).Value_Lambda([Volume] { return Volume->GetVolume(); })
										.OnValueChanged_UObject(Volume, &UMasterVolumeSubsystem::SetVolume)
										.OnMouseCaptureEnd_UObject(Volume, &UMasterVolumeSubsystem::Save)
										.OnControllerCaptureEnd_UObject(Volume, &UMasterVolumeSubsystem::Save)
									]
									+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
									[ MenuButton(LOCTEXT("Back", "Назад"), ShowPage(0)) ]
								]
							]
						]
					]
				]
			]
		];
	GetWorld()->GetGameViewport()->AddViewportWidgetContent(Menu.ToSharedRef(), 10);
	FInputModeGameAndUI Input;
	Input.SetHideCursorDuringCapture(false);
	Input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Input);
	bShowMouseCursor = true;
}

void AMainMenuController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Menu.IsValid())
	{
		if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
		{
			Viewport->RemoveViewportWidgetContent(Menu.ToSharedRef());
		}
		Pages.Reset();
		Menu.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

#undef LOCTEXT_NAMESPACE
