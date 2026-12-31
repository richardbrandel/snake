#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "SnakeWorld.generated.h"

class ASnakePawn;
class AVictim;
class UStaticMesh;
class UStaticMeshComponent;
class USceneComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UMaterialInterface;

USTRUCT()
struct FRoomRuntime
{
	GENERATED_BODY()

	UPROPERTY() FString Key;
	UPROPERTY() FString Title;
	UPROPERTY() FString BitePart;
	UPROPERTY() FString BiteLine;
	UPROPERTY() FVector Center = FVector::ZeroVector;
	UPROPERTY() FVector Opening = FVector::ZeroVector;
	UPROPERTY() FVector CamLoc = FVector::ZeroVector;
	UPROPERTY() FRotator CamRot = FRotator::ZeroRotator;
	UPROPERTY() TArray<AVictim*> Victims;
	UPROPERTY() bool bBitten = false;
};

UCLASS()
class SNAKE_API ASnakeWorld : public AActor
{
	GENERATED_BODY()

public:
	ASnakeWorld();

	virtual void Tick(float DeltaSeconds) override;

	bool TryBite(const FVector& HeadLocation, const FVector& Forward, FString& OutLine);
	AVictim* FindBiteTarget(const FVector& HeadLocation, const FVector& Forward) const;
	bool RequestSlipAway();
	void EnterRoom(int32 Index);
	void EnterSewer();

	bool IsSplit() const { return CurrentRoom >= 0; }
	UTextureRenderTarget2D* GetRoomRT() const { return RoomRT; }
	FString GetRoomTitle() const;
	FString GetPrompt() const;
	int32 GetVisitedCount() const;
	int32 GetRoomCount() const { return Rooms.Num(); }
	bool IsComplete() const { return bComplete; }
	FString GetObjective() const;
	// Opt-in -SnakeGameplayCheck only; test teleports verify rules, not navigation.
	void StartGameplayCheck();

protected:
	virtual void BeginPlay() override;

	void BuildStreet();
	void BuildSewer();
	UMaterialInterface* FixtureMaterial(const TCHAR* Name, const FLinearColor& Color);
	void BuildRooms();
	void DressKitchen(const FVector& C);
	TWeakObjectPtr<AVictim> ReactionSubject;
	float ReactionTime = 0.f;
	void SpawnRoomCast(int32 Index);
	void ReleaseRoomCast();
	void GameplayQAStep();
	void GameplayQACheck(const TCHAR* Check, bool bPassed, const FString& Detail);
	void GameplayQAVerifyRoom(bool bReentry);
	void GameplayQAPlaceSnake(const FVector& Location, const FVector& Forward, const TCHAR* Reason);
	void FinishGameplayCheck();
	void BuildRoom(int32 Index, int32 Type, const FString& Key, const FString& Title,
		const FString& BitePart, const FString& BiteLine, const FLinearColor& FloorColor,
		const FLinearColor& WallColor, const FLinearColor& AccentColor);
	void BuildFixture(int32 Type, const FVector& C, const FLinearColor& Accent, const FLinearColor& Wall);
	void DressRoom(int32 Type, const FVector& C, const FLinearColor& Accent, const FLinearColor& Wall);
	void SpawnVictim(int32 RoomIndex, const FVector& Home, float Yaw, const FString& Name,
		const FString& BitePart, const FString& BiteLine, bool bFemale, const FLinearColor& Shirt);
	void MakeSign(const FString& Text, const FVector& Location, const FRotator& Rotation, float Size,
		const FColor& Color);

	UStaticMeshComponent* MakePart(UStaticMesh* Mesh, const FVector& Location, const FRotator& Rotation,
		const FVector& Scale, const FLinearColor& Color, bool bCollision = true,
		const TCHAR* Surface = TEXT("M_Plaster"));

	UPROPERTY()
	USceneComponent* Root;

	UPROPERTY()
	TArray<UStaticMeshComponent*> Parts;
	// Cutaway only for the spectator capture; gameplay visibility/collision stays intact.
	UPROPERTY()
	TArray<UStaticMeshComponent*> OverviewOccluders;

	UPROPERTY()
	TArray<AVictim*> AllVictims;

	UPROPERTY()
	USceneCaptureComponent2D* RoomCapture;

	UPROPERTY()
	UTextureRenderTarget2D* RoomRT;

	UPROPERTY()
	TArray<FRoomRuntime> Rooms;

	UPROPERTY()
	ASnakePawn* Snake;

	TArray<FVector> TunnelPoints;
	TArray<FVector> TunnelDirections;
	TArray<int32> TunnelRooms;
	TSet<FString> BittenCharacters;
	FVector GrateLocation = FVector(620.f, 0.f, 1.5f);
	FVector SewerStart = FVector(3450.f, 0.f, 8.f);

	int32 CurrentRoom = -1; // -1 street, -2 sewer, >= 0 room index
	float TransitionCooldown = 0.f;
	bool bComplete = false;

	FTimerHandle GameplayQATimer;
	bool bGameplayQARunning = false;
	int32 GameplayQAStage = 0;
	int32 GameplayQARoom = 0;
	int32 GameplayQAChecks = 0;
	int32 GameplayQAFailures = 0;
	int32 GameplayQARoomsChecked = 0;
	float GameplayQAEntryTime = 0.f;
	FString GameplayQABittenName;
	FVector GameplayQAExit = FVector::ZeroVector;
};
