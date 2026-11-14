#include "SnakeGameMode.h"

#include "SnakePawn.h"
#include "SnakePlayerController.h"
#include "SnakeHUD.h"
#include "SnakeWorld.h"

#include "Engine/World.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/PlayerController.h"

ASnakeGameMode::ASnakeGameMode()
{
	DefaultPawnClass = ASnakePawn::StaticClass();
	PlayerControllerClass = ASnakePlayerController::StaticClass();
	HUDClass = ASnakeHUD::StaticClass();
}

void ASnakeGameMode::BeginPlay()
{
	Super::BeginPlay();

	GetWorld()->SpawnActor<ASnakeWorld>(ASnakeWorld::StaticClass(), FTransform::Identity);

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (ASnakePawn* Snake = Cast<ASnakePawn>(PC->GetPawn()))
		{
			Snake->SetActorLocation(FVector(0.f, 0.f, 120.f));
		}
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

	if (FParse::Param(FCommandLine::Get(), TEXT("SnakeAutoBite")))
	{
		FTimerHandle BiteTimer;
		GetWorldTimerManager().SetTimer(BiteTimer, [this]()
		{
			if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
			{
				if (ASnakePawn* S = Cast<ASnakePawn>(PC->GetPawn()))
				{
					S->Bite();
				}
			}
		}, 4.2f, false);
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
		}, 5.2f, false);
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
			const float X = 4100.f + (DemoTunnel / 2) * 700.f;
			const float Y = (DemoTunnel % 2 == 0) ? 330.f : -330.f;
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
