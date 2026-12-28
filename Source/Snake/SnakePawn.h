#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "SnakePawn.generated.h"

class USphereComponent;
class UFloatingPawnMovement;
class USpringArmComponent;
class UCameraComponent;
class UStaticMesh;
class UStaticMeshComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;

UCLASS()
class SNAKE_API ASnakePawn : public APawn
{
	GENERATED_BODY()

public:
	ASnakePawn();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	void Bite();
	void ShowMessage(const FString& Message, float Seconds = 2.5f);
	FString GetStatusMessage() const;
	FString GetBiteMessage() const;

	int32 GetBiteCount() const { return BiteCount; }
	bool IsEmerged() const { return bEmerged; }
	void SetEmerged(bool bNewEmerged);

	void BeginEmergence(const FVector& HeadStart, const FVector& HeadEnd);
	void EndEmergence();
	void ResetBody();
	void SlipAway();
	UTextureRenderTarget2D* GetSnakeRT() const { return SnakeRT; }

protected:
	virtual void BeginPlay() override;

	void MoveForward(float Value);
	void MoveRight(float Value);
	void Turn(float Value);
	void LookUp(float Value);

	void BuildBody();
	void UpdateBody(float DeltaSeconds);
	void SnapToGround();

	UStaticMeshComponent* MakePart(UStaticMesh* Mesh, const FVector& Location, const FRotator& Rotation,
		const FVector& Scale, const FLinearColor& Color);

	UPROPERTY(VisibleAnywhere, Category = "Snake")
	USphereComponent* HeadCollision;

	UPROPERTY(VisibleAnywhere, Category = "Snake")
	UFloatingPawnMovement* FloatingMovement;

	UPROPERTY(VisibleAnywhere, Category = "Snake")
	USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Snake")
	UCameraComponent* Camera;

	UPROPERTY()
	TArray<UStaticMeshComponent*> BodySegments;

	UPROPERTY()
	USceneCaptureComponent2D* SnakeCapture;

	UPROPERTY()
	UTextureRenderTarget2D* SnakeRT;

	UPROPERTY()
	UStaticMeshComponent* HeadMesh;

	UPROPERTY()
	UStaticMeshComponent* MouthMesh;

	UPROPERTY()
	UStaticMeshComponent* LeftEye;

	UPROPERTY()
	UStaticMeshComponent* RightEye;

	UPROPERTY()
	TArray<UStaticMeshComponent*> UpperTeeth;

	UPROPERTY()
	TArray<UStaticMeshComponent*> LowerTeeth;

	float ForwardInput = 0.f;
	float RightInput = 0.f;
	float BiteCooldown = 0.f;
	float BiteAnimTime = 0.f;
	int32 BiteCount = 0;
	bool bEmerged = false;
	bool bBodyInitialized = false;
	bool bEmerging = false;
	float EmergeTime = 0.f;
	float EmergeDuration = 1.4f;
	FVector EmergeStart = FVector::ZeroVector;
	FVector EmergeEnd = FVector::ZeroVector;

	FString StatusMessage;
	float StatusMessageUntil = 0.f;
	FString BiteMessage;
	float BiteMessageUntil = 0.f;
	float DebugLogTimer = 0.f;
	float NextBodyWarn = 0.f;

	static constexpr int32 BodySegmentCount = 30;
	static constexpr float BodySpacing = 2.7f;
};
