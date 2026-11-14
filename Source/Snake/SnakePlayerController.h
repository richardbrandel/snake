#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SnakePlayerController.generated.h"

UCLASS()
class SNAKE_API ASnakePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ASnakePlayerController();

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	void QuitGame();
};
