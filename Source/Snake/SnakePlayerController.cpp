#include "SnakePlayerController.h"

#include "Kismet/KismetSystemLibrary.h"

ASnakePlayerController::ASnakePlayerController()
{
	bShowMouseCursor = false;
}

void ASnakePlayerController::BeginPlay()
{
	Super::BeginPlay();

	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
}

void ASnakePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (InputComponent)
	{
		InputComponent->BindAction("Quit", IE_Pressed, this, &ASnakePlayerController::QuitGame);
	}
}

void ASnakePlayerController::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}
