#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SnakeGameMode.generated.h"

class AVictim;

UCLASS()
class SNAKE_API ASnakeGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASnakeGameMode();

protected:
	virtual void BeginPlay() override;
	void StartPortraitItem();
	void CapturePortraitItem();
	void AdvancePortraitItem();
	TArray<FString> PortraitNames;
	TWeakObjectPtr<AVictim> PortraitSubject;
	int32 PortraitIndex = 0;
	float PortraitDelay = 4.f;
};
