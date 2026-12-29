#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Victim.generated.h"

class UCapsuleComponent;
class USkeletalMeshComponent;
class UAnimSequence;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class SNAKE_API AVictim : public AActor
{
	GENERATED_BODY()

public:
	AVictim();

	virtual void Tick(float DeltaSeconds) override;

	void Configure(const FString& InName, const FString& InBitePart, const FString& InBiteLine,
		const FVector& InHome, const FRotator& InFacing, bool bInFemale, const FLinearColor& InShirt);

	void Panic();
	void GetBitten();

	bool IsBitten() const { return bBitten; }
	FString GetBitePart() const { return BitePart; }
	FString GetBiteLine() const { return BiteLine; }
	FString GetVictimName() const { return VictimName; }

protected:
	virtual void BeginPlay() override;

	void BuildFallback(const FLinearColor& Shirt);
	void AddClothes();
	void Retarget();
	void PlayAnim(UAnimSequence* Anim, bool bLoop);
	/** Maya (the Character Library MetaHuman) is drawn as a nested BP_Maya actor while the
	 *  original mannequin stays attached and hidden as the gameplay/fallback body. */
	void BuildMaya();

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
	float RetargetTimer = 0.f;
	float Speed = 260.f;
	bool bBitten = false;
	bool bFemale = false;
	bool bFallback = false;
	bool bMaya = false;
	bool bPanicking = false;
	float PanicDelay = 0.f;
	FString VictimName;
	FString BitePart;
	FString BiteLine;
	FLinearColor ShirtColor = FLinearColor::Gray;
};
