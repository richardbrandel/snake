#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "SnakePawn.generated.h"

class USphereComponent;
class AVictim;
class UFloatingPawnMovement;
class USpringArmComponent;
class UCameraComponent;
class UStaticMesh;
class UStaticMeshComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UProceduralMeshComponent;
class UMaterialInterface;

UCLASS()
class SNAKE_API ASnakePawn : public APawn
{
	GENERATED_BODY()

public:
	ASnakePawn();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	void Bite();
	bool BiteReady() const { return !bEmerging && !IsHolding() && BiteCooldown <= 0.f; }
	bool IsHolding() const { return HoldEnd > 0.; }
	float HoldRemaining() const;
	AVictim* HeldPerson() const;
	void Latch(AVictim* Person);
	void ReleaseBite();
	FVector BiteAim() const { return GetControlRotation().Vector().GetSafeNormal2D(); }
	FVector2D StrikePoint(const FVector& Point) const;
	void ShowMessage(const FString& Message, float Seconds = 2.5f);
	FString GetStatusMessage() const;
	FString GetBiteMessage() const;

	int32 GetBiteCount() const { return BiteCount; }
	bool IsEmerged() const { return bEmerged; }
	void SetEmerged(bool bNewEmerged);

	void BeginEmergence(const FVector& HeadStart, const FVector& HeadEnd);
	void BeginFixtureEmergence(const FVector& Opening, float FloorZ, float FrontExtent, bool bRaised);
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
	void UpdateSkin();
	void UpdateFace();
	void FollowBite();
	TWeakObjectPtr<AVictim> Held;
	double HoldEnd = 0.;
	FVector PreBite = FVector::ZeroVector;
	FVector BiteCamera = FVector::ZeroVector;
	FVector SampleTrail(float Distance) const;
	FVector SampleEmergenceRoute(float Distance) const;
	void StartEmergenceRoute(float Duration);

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
	UProceduralMeshComponent* SkinMesh;

	UPROPERTY()
	USceneCaptureComponent2D* SnakeCapture;

	UPROPERTY()
	UTextureRenderTarget2D* SnakeRT;

	UPROPERTY()
	UProceduralMeshComponent* JawMesh;

	UPROPERTY()
	UProceduralMeshComponent* TongueMesh;

	UPROPERTY()
	UStaticMeshComponent* LeftEye;

	UPROPERTY()
	UStaticMeshComponent* RightEye;

	UPROPERTY()
	TArray<UMaterialInterface*> SkinMaterials;

	// World-space distance-sampled trail and skin rings; geometry is separate from
	// the collision primitive and never inherits its rotation a second time.
	TArray<FVector> Trail;
	TArray<FVector> Spine;
	TArray<FVector> SkinVertices;
	TArray<FVector> SkinNormals;
	TArray<FVector2D> SkinUV;
	TArray<FLinearColor> SkinColors;
	TArray<int32> SkinTriangles[3];
	float TravelDistance = 0.f;
	bool bSkinCreated = false;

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
	TArray<FVector> EmergeRoute;
	TArray<float> EmergeRouteLengths;
	float EmergeRouteDistance = 0.f;
	float EmergeFloorZ = 0.f;
	float EmergeFrontY = 0.f;
	bool bFixtureEmergence = false;
	FVector EmergeStart = FVector::ZeroVector;
	FVector EmergeEnd = FVector::ZeroVector;

	FString StatusMessage;
	float StatusMessageUntil = 0.f;
	FString BiteMessage;
	float BiteMessageUntil = 0.f;
	float NextBodyWarn = 0.f;

	static constexpr float TrailSpacing = 0.75f;
};
