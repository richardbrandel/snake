#include "SnakeGameMode.h"

#include "SnakePawn.h"
#include "SnakePlayerController.h"
#include "SnakeHUD.h"
#include "SnakeWorld.h"
#include "Victim.h"
#include "SnakeCastRoster.h"

#include "Engine/World.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/RectLight.h"
#include "Components/StaticMeshComponent.h"
#include "Components/RectLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

ASnakeGameMode::ASnakeGameMode()
{
	DefaultPawnClass = ASnakePawn::StaticClass();
	PlayerControllerClass = ASnakePlayerController::StaticClass();
	HUDClass = ASnakeHUD::StaticClass();
}

void ASnakeGameMode::BeginPlay()
{
	Super::BeginPlay();

	// Isolated inspection stage: animal detail or a named cast portrait.
	FString PortraitName;
	FParse::Value(FCommandLine::Get(), TEXT("SnakePortrait="), PortraitName);
	const bool bPortraitAll = FParse::Param(FCommandLine::Get(), TEXT("SnakePortraitAll"));
	if (bPortraitAll) PortraitName = SnakeCast[0].Name;
	if (FParse::Param(FCommandLine::Get(), TEXT("SnakeDetail")) || !PortraitName.IsEmpty())
	{
		const bool bPortrait = !PortraitName.IsEmpty();
		APlayerController* PC = GetWorld()->GetFirstPlayerController();
		ASnakePawn* S = PC ? Cast<ASnakePawn>(PC->GetPawn()) : nullptr;
		if (!S) return;
		S->SetActorLocation(FVector(0, 0, 3.95f));
		S->ResetBody();
		if (bPortrait)
		{
			S->SetActorHiddenInGame(true);
		}
		if (PC->GetHUD()) PC->GetHUD()->bShowHUD = false;
		AStaticMeshActor* Floor = GetWorld()->SpawnActor<AStaticMeshActor>(FVector(0, 0, -5), FRotator::ZeroRotator);
		Floor->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Floor->SetActorScale3D(FVector(30, 30, 0.1f));
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, Floor);
		Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(.19f, .19f, .17f));
		Floor->GetStaticMeshComponent()->SetMaterial(0, Mat);
		for (int32 Side : {-1, 1})
		{
			const FVector Pos(bPortrait ? 140 : -40, Side * 120, bPortrait ? 230 : 170);
			const FVector Aim = bPortrait ? FVector(0, 0, 100) : FVector(-40, 0, 0);
			ARectLight* Light = GetWorld()->SpawnActor<ARectLight>(Pos, (Aim - Pos).Rotation());
			Light->SetMobility(EComponentMobility::Movable);
			URectLightComponent* LC = CastChecked<URectLightComponent>(Light->GetLightComponent());
			LC->SetIntensity(Side < 0 ? 3500.f : 1700.f);
			LC->SetSourceWidth(100.f); LC->SetSourceHeight(100.f); LC->SetAttenuationRadius(1500.f);
		}
		ACameraActor* View = GetWorld()->SpawnActor<ACameraActor>();
		View->GetCameraComponent()->SetFieldOfView(bPortrait ? 35.f : 55.f);
		PC->SetViewTarget(View);
		const bool bMotion = FParse::Param(FCommandLine::Get(), TEXT("SnakeDetailMotion"));
		FTimerHandle Follow;
		GetWorldTimerManager().SetTimer(Follow, [this, S, View, bMotion, bPortrait]()
		{
			if (bPortrait)
			{
				View->SetActorLocation(FVector(530, -230, 108));
				View->SetActorRotation((FVector(0, 0, 92) - View->GetActorLocation()).Rotation());
				return;
			}
			if (bMotion)
			{
				// A bounded circle keeps the animal inside the lit inspection stage.
				const float Yaw = GetWorld()->GetTimeSeconds() * 65.f;
				S->SetActorRotation(FRotator(0, Yaw, 0));
				S->AddMovementInput(S->GetActorForwardVector(), 1.f);
			}
			const FVector Head = S->GetActorLocation();
			const FVector Forward = S->GetActorForwardVector();
			const FVector Right = S->GetActorRightVector();
			View->SetActorLocation(Head - Forward * 60.f - Right * 105.f + FVector(0, 0, 65));
			View->SetActorRotation((Head - Forward * 40.f - View->GetActorLocation()).Rotation());
		}, 1.f / 60.f, true);
		float Delay = 4.f;
		FParse::Value(FCommandLine::Get(), TEXT("SnakeShotDelay="), Delay);
		if (bPortrait)
		{
			if (bPortraitAll)
				for (const FSnakeCastEntry& Person : SnakeCast) PortraitNames.Add(Person.Name);
			else PortraitNames.Add(PortraitName);
			PortraitDelay = FMath::Max(2.f, Delay);
			StartPortraitItem();
			return;
		}
		FTimerHandle Shot;
		GetWorldTimerManager().SetTimer(Shot, [this, PC, bPortrait]()
		{
			FScreenshotRequest::RequestScreenshot(bPortrait ? TEXT("SnakePortrait") : TEXT("SnakeDetail"), false, false);
			FTimerHandle Quit;
			GetWorldTimerManager().SetTimer(Quit, [this, PC]()
			{ UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false); }, 1.f, false);
		}, Delay, false);
		return;
	}

	ASnakeWorld* World = GetWorld()->SpawnActor<ASnakeWorld>(ASnakeWorld::StaticClass(), FTransform::Identity);

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (ASnakePawn* Snake = Cast<ASnakePawn>(PC->GetPawn()))
		{
			Snake->SetActorLocation(FVector(0.f, 0.f, 120.f));
		}
	}

	// Rules-only QA owns its timing and explicit test placements. Never mix
	// demonstration bites, returns or screenshot quit timers into this mode.
	if (FParse::Param(FCommandLine::Get(), TEXT("SnakeGameplayCheck")))
	{
		if (World)
		{
			FTimerHandle QAStart;
			GetWorldTimerManager().SetTimer(QAStart, World, &ASnakeWorld::StartGameplayCheck, 1.f, false);
		}
		return;
	}

	// Harness: jump straight to a room for a screenshot.
	int32 DemoRoom = -1;
	if (FParse::Value(FCommandLine::Get(), TEXT("SnakeDemoRoom="), DemoRoom) && DemoRoom >= 0)
	{
		FTimerHandle Demo;
		GetWorldTimerManager().SetTimer(Demo, [this, DemoRoom]()
		{
			TActorIterator<ASnakeWorld> It(GetWorld());
			if (It)
			{
				(*It)->EnterRoom(DemoRoom);
			}
		}, 1.5f, false);
	}

	// With -SnakeDemoRoom=1: exercise normal pawn bites from the end of
	// emergence. No actor placement, range override or reset between bites.
	if (DemoRoom == 1 && FParse::Param(FCommandLine::Get(), TEXT("SnakeKitchenCheck")))
	{
		auto At = [this](float Delay, TFunction<void()> Action)
		{
			FTimerHandle Timer;
			GetWorldTimerManager().SetTimer(Timer, MoveTemp(Action), Delay, false);
		};
		At(4.65f, []{ FScreenshotRequest::RequestScreenshot(TEXT("KitchenStatue"),true,false); });
		At(5.85f, []{ FScreenshotRequest::RequestScreenshot(TEXT("KitchenAim"),true,false); });
		At(6.15f, [this]{ CastChecked<ASnakePawn>(GetWorld()->GetFirstPlayerController()->GetPawn())->Bite(); });
		At(6.67f, []{ FScreenshotRequest::RequestScreenshot(TEXT("KitchenPriya"),true,false); });
		At(8.05f, [this]{ CastChecked<ASnakePawn>(GetWorld()->GetFirstPlayerController()->GetPawn())->Bite(); });
		At(10.f, []{ FScreenshotRequest::RequestScreenshot(TEXT("KitchenHold"),true,false); });
		At(15.7f, [this]{
			auto* S=CastChecked<ASnakePawn>(GetWorld()->GetFirstPlayerController()->GetPawn());
			UE_LOG(LogTemp,Display,TEXT("HOLD CHECK late remaining=%.3f count=%d"),S->HoldRemaining(),S->GetBiteCount());
		});
		At(16.5f, [this]{
			auto* S=CastChecked<ASnakePawn>(GetWorld()->GetFirstPlayerController()->GetPawn());
			S->Bite();
			TActorIterator<ASnakeWorld> It(GetWorld());
			UE_LOG(LogTemp,Display,TEXT("HOLD CHECK repeat=%s count=%d rooms=%d"),S->HeldPerson() ? *S->HeldPerson()->GetVictimName() : TEXT("none"),S->GetBiteCount(),It ? (*It)->GetVisitedCount() : -1);
		});
		At(17.f, []{ FScreenshotRequest::RequestScreenshot(TEXT("KitchenRepeat"),true,false); });
	}

	if (FParse::Param(FCommandLine::Get(), TEXT("SnakeAutoBite")))
	{
		FTimerHandle BiteTimer;
		GetWorldTimerManager().SetTimer(BiteTimer, [this]()
		{
			if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
			{
				if (ASnakePawn* S = Cast<ASnakePawn>(PC->GetPawn()))
				{
					// Aim the test bite as a player would; never teleport either actor
					// or bypass the normal range/direction checks in TryBite.
					AVictim* Nearest = nullptr;
					float Distance = TNumericLimits<float>::Max();
					for (TActorIterator<AVictim> It(GetWorld()); It; ++It)
					{
						const float D = FVector::DistSquared(S->GetActorLocation(), It->GetActorLocation());
						if (!It->IsBitten() && D < Distance) { Nearest = *It; Distance = D; }
					}
					if (Nearest)
					{
						const float Yaw = (Nearest->GetActorLocation() - S->GetActorLocation()).Rotation().Yaw;
						S->SetActorRotation(FRotator(0, Yaw, 0));
						PC->SetControlRotation(FRotator(-8, Yaw, 0));
					}
					S->Bite();
				}
			}
		}, 6.5f, false);
	}

	if (FParse::Param(FCommandLine::Get(), TEXT("SnakeAutoReturn")))
	{
		FTimerHandle ReturnTimer;
		GetWorldTimerManager().SetTimer(ReturnTimer, [this]()
		{
			if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
			{
				if (ASnakePawn* S = Cast<ASnakePawn>(PC->GetPawn()))
				{
					S->SlipAway();
				}
			}
		}, 8.2f, false);
	}

	int32 DemoTunnel = -1;
	if (FParse::Value(FCommandLine::Get(), TEXT("SnakeDemoTunnel="), DemoTunnel) && DemoTunnel >= 0)
	{
		FTimerHandle SewerTimer;
		GetWorldTimerManager().SetTimer(SewerTimer, [this]()
		{
			TActorIterator<ASnakeWorld> It(GetWorld());
			if (It) { (*It)->EnterSewer(); }
		}, 0.8f, false);

		FTimerHandle TunnelTimer;
		GetWorldTimerManager().SetTimer(TunnelTimer, [this, DemoTunnel]()
		{
			if (DemoTunnel > 8) return;
			const float X = DemoTunnel == 8 ? 6760.f : 4100.f + (DemoTunnel / 2) * 700.f;
			const float Y = DemoTunnel == 8 ? 0.f : ((DemoTunnel % 2 == 0) ? 560.f : -560.f);
			if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
			{
				if (APawn* P = PC->GetPawn())
				{
					P->SetActorLocation(FVector(X, Y, 10.f));
				}
			}
		}, 1.8f, false);
	}

	if (FParse::Param(FCommandLine::Get(), TEXT("SnakeDemoGrate")))
	{
		FTimerHandle GrateTimer;
		GetWorldTimerManager().SetTimer(GrateTimer, [this]()
		{
			if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
			{
				if (APawn* P = PC->GetPawn())
				{
					P->SetActorLocation(FVector(620.f, 0.f, 10.f));
				}
			}
		}, 1.0f, false);
	}

	if (FParse::Param(FCommandLine::Get(), TEXT("SnakeDemoSewer")))
	{
		FTimerHandle Demo;
		GetWorldTimerManager().SetTimer(Demo, [this]()
		{
			TActorIterator<ASnakeWorld> It(GetWorld());
			if (It)
			{
				(*It)->EnterSewer();
			}
		}, 1.0f, false);
		FTimerHandle Look;
		GetWorldTimerManager().SetTimer(Look, [this]()
		{
			float Pitch = -10.f;
			if (FParse::Value(FCommandLine::Get(), TEXT("SnakeSewerPitch="), Pitch))
				GetWorld()->GetFirstPlayerController()->SetControlRotation(FRotator(Pitch, 0, 0));
		}, 2.f, false);
	}

	// Harness: -SnakeShot fires one screenshot of the running game and quits.
	if (FParse::Param(FCommandLine::Get(), TEXT("SnakeShot")))
	{
		float Delay = 2.0f;
		FParse::Value(FCommandLine::Get(), TEXT("SnakeShotDelay="), Delay);

		FTimerHandle ShotTimer;
		GetWorldTimerManager().SetTimer(ShotTimer, [this]()
		{
			FScreenshotRequest::RequestScreenshot(TEXT("M0"), true, false);
			FTimerHandle QuitTimer;
			GetWorldTimerManager().SetTimer(QuitTimer, [this]()
			{
				UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(),
					EQuitPreference::Quit, false);
			}, 1.0f, false);
		}, Delay, false);
	}
}

void ASnakeGameMode::StartPortraitItem()
{
	if (!PortraitNames.IsValidIndex(PortraitIndex)) return;
	const FTransform Spawn(FRotator::ZeroRotator, FVector(0, 0, 88));
	AVictim* Person = GetWorld()->SpawnActorDeferred<AVictim>(AVictim::StaticClass(), Spawn, this);
	if (!Person)
	{
		UE_LOG(LogTemp, Error, TEXT("SNAKE PORTRAIT spawn failed name=%s"), *PortraitNames[PortraitIndex]);
		AdvancePortraitItem();
		return;
	}
	Person->Configure(PortraitNames[PortraitIndex], TEXT("hand"), TEXT(""), Spawn.GetLocation(),
		FRotator::ZeroRotator, false, FLinearColor::Gray);
	Person->SetRoomCenter(FVector::ZeroVector);
	Person->FinishSpawning(Spawn);
	PortraitSubject = Person;
	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, this, &ASnakeGameMode::CapturePortraitItem, PortraitDelay, false);
}

void ASnakeGameMode::CapturePortraitItem()
{
	const FString Name = PortraitNames[PortraitIndex];
	const FString Filename = PortraitNames.Num() > 1 ? TEXT("Portrait_") + Name : TEXT("SnakePortrait");
	FScreenshotRequest::RequestScreenshot(Filename, false, false);
	UE_LOG(LogTemp, Display, TEXT("SNAKE PORTRAIT CAPTURE name=%s file=%s"), *Name, *Filename);
	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, this, &ASnakeGameMode::AdvancePortraitItem, 1.f, false);
}

void ASnakeGameMode::AdvancePortraitItem()
{
	if (PortraitSubject.IsValid()) PortraitSubject->Destroy();
	PortraitSubject.Reset();
	++PortraitIndex;
	if (!PortraitNames.IsValidIndex(PortraitIndex))
	{
		UE_LOG(LogTemp, Display, TEXT("SNAKE PORTRAIT COMPLETE count=%d"), PortraitNames.Num());
		UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false);
		return;
	}
	if (GEngine) GEngine->ForceGarbageCollection(true);
	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, this, &ASnakeGameMode::StartPortraitItem, 1.f, false);
}
