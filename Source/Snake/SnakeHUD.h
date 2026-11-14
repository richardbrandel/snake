#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SnakeHUD.generated.h"

UCLASS()
class SNAKE_API ASnakeHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
