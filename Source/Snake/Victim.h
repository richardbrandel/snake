#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Victim.generated.h"

class UCapsuleComponent;
class USkeletalMeshComponent;
class UAnimSequence;
class UStaticMeshComponent;
class UTextRenderComponent;
class UProceduralMeshComponent;

UCLASS()
class SNAKE_API AVictim : public AActor
{
	GENERATED_BODY()

public:
	AVictim();

	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void Configure(const FString& InName, const FString& InBitePart, const FString& InBiteLine,
		const FVector& InHome, const FRotator& InFacing, bool bInFemale, const FLinearColor& InShirt);

	void Panic();
	void GetBitten();
	FVector BitePoint() const;
	FVector BiteOutside() const;
	void Released() { bHeld = false; RetargetTimer = 0.f; }
	FVector EyeCentre() const;
	void SetRoomCenter(const FVector& Center) { RoomCenter = Center; }
	void RestoreBittenState() { bBitten = true; }

	bool IsBitten() const { return bBitten; }
	FString GetBitePart() const { return BitePart; }
	FString GetBiteLine() const { return BiteLine; }
	FString GetVictimName() const { return VictimName; }
	// Structural QA only: image review is still required for appearance/wardrobe.
	bool HasCharacterVisual() const
	{
		return bMaya && !bFallback && MayaBody != nullptr && IsValid(MayaActor) && !MayaActor->IsHidden();
	}

protected:
	virtual void BeginPlay() override;

	void BuildFallback(const FLinearColor& Shirt);
	void AddClothes();
	void Retarget();
	void FollowFloorSupport();
	void PlayAnim(UAnimSequence* Anim, bool bLoop);
	/** Assembled character owns rendering; this actor owns navigation and collision. */
	bool BuildCharacter();
	bool IsKitchen() const { return VictimName == TEXT("Priya") || VictimName == TEXT("Ravi"); }
	void StartStumble();
	void UpdateStumble(float Dt);
	UPROPERTY() UProceduralMeshComponent* Dress = nullptr;
	UPROPERTY() USkeletalMeshComponent* Face = nullptr;
	UPROPERTY() TArray<UStaticMeshComponent*> ShockEyes;
	FVector StumbleStart = FVector::ZeroVector;
	FVector StumbleStep = FVector::ZeroVector;
	float Shock = 0.f;

	UPROPERTY()
	UCapsuleComponent* Capsule;

	UPROPERTY()
	USkeletalMeshComponent* Skeleton;

	UPROPERTY()
	UTextRenderComponent* Shout;

	UPROPERTY()
	TArray<UStaticMeshComponent*> FallbackParts;

	UPROPERTY()
	UStaticMeshComponent* LeftArm;

	UPROPERTY()
	UStaticMeshComponent* RightArm;

	UPROPERTY()
	UStaticMeshComponent* Shirt;

	UPROPERTY()
	UStaticMeshComponent* Pants;

	UPROPERTY()
	UStaticMeshComponent* Hair;

	UPROPERTY()
	TArray<UStaticMeshComponent*> FaceParts;

	UPROPERTY()
	UAnimSequence* IdleAnim;

	UPROPERTY()
	UAnimSequence* JogAnim;

	UPROPERTY()
	UAnimSequence* DeathAnim;

	UPROPERTY()
	AActor* MayaActor;

	UPROPERTY()
	USkeletalMeshComponent* MayaBody;

	UPROPERTY()
	UAnimSequence* MayaIdleAnim;

	UPROPERTY()
	UAnimSequence* MayaJogAnim;

	UPROPERTY()
	UAnimSequence* MayaDeathAnim;

	FVector HomeLocation = FVector::ZeroVector;
	FRotator HomeFacing = FRotator::ZeroRotator;
	FVector MoveTarget = FVector::ZeroVector;
	FVector RoomCenter = FVector::ZeroVector;
	float RetargetTimer = 0.f;
	float Speed = 190.f;
	float CurrentSpeed = 0.f;
	bool bPlayingJog = false;
	bool bBitten = false;
	bool bHeld = false;
	float NextCry = 0.f;
	bool bFemale = false;
	bool bFallback = false;
	bool bMaya = false;
	bool bPanicking = false;
	float PanicDelay = 0.f;
	bool bMovementDebug = false;
	float NextMovementLogTime = 0.f;
	float NextEscapeLogTime = 0.f;
	float NextSupportLogTime = 0.f;
	FString VictimName;
	FString BitePart;
	FString BiteLine;
	FLinearColor ShirtColor = FLinearColor::Gray;
};
