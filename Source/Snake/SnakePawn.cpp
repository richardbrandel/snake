#include "SnakePawn.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "SnakeWorld.h"

ASnakePawn::ASnakePawn()
{
	PrimaryActorTick.bCanEverTick = true;

	HeadCollision = CreateDefaultSubobject<USphereComponent>(TEXT("HeadCollision"));
	HeadCollision->InitSphereRadius(8.f);
	HeadCollision->SetCollisionProfileName(TEXT("Pawn"));
	HeadCollision->SetGenerateOverlapEvents(true);
	RootComponent = HeadCollision;

	FloatingMovement = CreateDefaultSubobject<UFloatingPawnMovement>(TEXT("FloatingMovement"));
	FloatingMovement->MaxSpeed = 420.f;
	FloatingMovement->Acceleration = 2400.f;
	FloatingMovement->Deceleration = 3200.f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 150.f;
	CameraBoom->SocketOffset = FVector(0.f, 0.f, 52.f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 14.f;
	CameraBoom->bDoCollisionTest = false;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;
	Camera->FieldOfView = 82.f;

	AutoPossessPlayer = EAutoReceiveInput::Disabled;
}

void ASnakePawn::BeginPlay()
{
	Super::BeginPlay();

	BuildBody();

	SnakeRT = NewObject<UTextureRenderTarget2D>(this);
	SnakeRT->RenderTargetFormat = RTF_RGBA8;
	SnakeRT->InitAutoFormat(640, 720);
	SnakeRT->ClearColor = FLinearColor::Black;
	SnakeRT->UpdateResourceImmediate(true);

	SnakeCapture = NewObject<USceneCaptureComponent2D>(this);
	SnakeCapture->RegisterComponent();
	SnakeCapture->AttachToComponent(Camera, FAttachmentTransformRules::KeepRelativeTransform);
	SnakeCapture->SetRelativeLocation(FVector::ZeroVector);
	SnakeCapture->TextureTarget = SnakeRT;
	SnakeCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	SnakeCapture->bCaptureEveryFrame = false;
	SnakeCapture->bCaptureOnMovement = false;
	SnakeCapture->FOVAngle = 95.f;

	// Nothing sensible exists before the world builder runs; start above it.
	SetActorLocation(FVector(0.f, 0.f, 140.f));

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		FRotator Rot = PC->GetControlRotation();
		Rot.Pitch = -8.f;
		Rot.Yaw = 0.f;
		PC->SetControlRotation(Rot);
	}
}

UStaticMeshComponent* ASnakePawn::MakePart(UStaticMesh* Mesh, const FVector& Location, const FRotator& Rotation,
	const FVector& Scale, const FLinearColor& Color)
{
	if (!Mesh)
	{
		return nullptr;
	}

	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
	Part->RegisterComponent();
	Part->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepRelativeTransform);
	Part->SetStaticMesh(Mesh);
	Part->SetRelativeLocation(Location);
	Part->SetRelativeRotation(Rotation);
	Part->SetRelativeScale3D(Scale);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetGenerateOverlapEvents(false);
	Part->SetCastShadow(true);
	Part->SetMobility(EComponentMobility::Movable);

	if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, this);
		if (MID)
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
			Part->SetMaterial(0, MID);
		}
	}

	return Part;
}

void ASnakePawn::BuildBody()
{
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Cone = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));

	const FLinearColor Skin(0.055f, 0.105f, 0.025f);
	const FLinearColor DarkSkin(0.025f, 0.05f, 0.012f);
	const FLinearColor Belly(0.22f, 0.24f, 0.10f);
	const FLinearColor MouthRed(0.24f, 0.012f, 0.018f);
	const FLinearColor Tooth(0.93f, 0.90f, 0.72f);
	const FLinearColor EyeBlack(0.005f, 0.005f, 0.003f);

	// A chunk of head, deliberately too big for a metre of snake.
	HeadMesh = MakePart(Sphere, FVector(3.f, 0.f, 0.f), FRotator::ZeroRotator,
		FVector(0.23f, 0.185f, 0.155f), Skin);

	// Wide grin: a dark red flattened mouth at the front of the face.
	MouthMesh = MakePart(Sphere, FVector(13.5f, 0.f, -2.2f), FRotator::ZeroRotator,
		FVector(0.055f, 0.135f, 0.045f), MouthRed);

	// Two rows of many teeth.
	for (int32 i = 0; i < 7; ++i)
	{
		const float Y = -8.4f + i * 2.8f;
		UStaticMeshComponent* Up = MakePart(Cone, FVector(15.2f, Y, 1.4f), FRotator(180.f, 0.f, 0.f),
			FVector(0.014f, 0.014f, 0.021f), Tooth);
		if (Up) { UpperTeeth.Add(Up); }

		UStaticMeshComponent* Low = MakePart(Cone, FVector(15.2f, Y, -5.4f), FRotator(0.f, 0.f, 0.f),
			FVector(0.012f, 0.012f, 0.018f), Tooth);
		if (Low) { LowerTeeth.Add(Low); }
	}

	LeftEye = MakePart(Sphere, FVector(9.5f, -5.8f, 8.0f), FRotator::ZeroRotator,
		FVector(0.050f, 0.050f, 0.050f), FLinearColor(0.72f, 0.55f, 0.08f));
	RightEye = MakePart(Sphere, FVector(9.5f, 5.8f, 8.0f), FRotator::ZeroRotator,
		FVector(0.050f, 0.050f, 0.050f), FLinearColor(0.72f, 0.55f, 0.08f));
	MakePart(Sphere, FVector(10.3f, -5.8f, 8.0f), FRotator::ZeroRotator,
		FVector(0.012f, 0.012f, 0.034f), EyeBlack);
	MakePart(Sphere, FVector(10.3f, 5.8f, 8.0f), FRotator::ZeroRotator,
		FVector(0.012f, 0.012f, 0.034f), EyeBlack);

	// Nostrils, a forked tongue and a few dark dorsal marks: reptile detail on a
	// deliberately cartoonish head.
	MakePart(Sphere, FVector(12.4f, -2.1f, 5.4f), FRotator::ZeroRotator,
		FVector(0.012f, 0.012f, 0.010f), DarkSkin);
	MakePart(Sphere, FVector(12.4f, 2.1f, 5.4f), FRotator::ZeroRotator,
		FVector(0.012f, 0.012f, 0.010f), DarkSkin);
	const FLinearColor TongueRed(0.35f, 0.02f, 0.03f);
	MakePart(Cube, FVector(18.2f, -1.2f, -3.6f), FRotator(0.f, 12.f, 0.f),
		FVector(0.06f, 0.006f, 0.006f), TongueRed);
	MakePart(Cube, FVector(18.2f, 1.2f, -3.6f), FRotator(0.f, -12.f, 0.f),
		FVector(0.06f, 0.006f, 0.006f), TongueRed);
	for (int32 i = 0; i < 6; ++i)
	{
		MakePart(Sphere, FVector(-2.f + i * 2.4f, (i % 2 == 0) ? -3.0f : 3.0f, 7.0f),
			FRotator::ZeroRotator, FVector(0.022f, 0.022f, 0.010f), DarkSkin);
	}

	// Crooked eyebrows: the mischief.
	MakePart(Cube, FVector(9.8f, -5.8f, 11.2f), FRotator(0.f, 0.f, 22.f),
		FVector(0.012f, 0.055f, 0.009f), DarkSkin);
	MakePart(Cube, FVector(9.8f, 5.8f, 11.2f), FRotator(0.f, 0.f, -22.f),
		FVector(0.012f, 0.055f, 0.009f), DarkSkin);

	// Body: 20 overlapping spheres at 4 cm, a denser chain so the animal reads as
	// continuous. Alternating bands give the back a pattern.
	for (int32 i = 0; i < BodySegmentCount; ++i)
	{
		const float Shade = (i % 4 < 2) ? 0.60f : 1.0f;
		UStaticMeshComponent* Seg = MakePart(Sphere, FVector(-12.f - i * BodySpacing, 0.f, 0.f),
			FRotator::ZeroRotator, FVector(0.076f, 0.076f, 0.074f), Skin * Shade);
		if (Seg) { BodySegments.Add(Seg); }
	}

	// A lighter patch under the head, visible when the animal rears up.
	MakePart(Sphere, FVector(5.f, 0.f, -7.5f), FRotator::ZeroRotator,
		FVector(0.16f, 0.14f, 0.045f), Belly);
}

void ASnakePawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	BiteCooldown = FMath::Max(0.f, BiteCooldown - DeltaSeconds);

	if (bEmerging)
	{
		EmergeTime += DeltaSeconds;
		const float Alpha = FMath::Clamp(EmergeTime / EmergeDuration, 0.f, 1.f);
		const float Smooth = Alpha * Alpha * (3.f - 2.f * Alpha);
		SetActorLocation(FMath::Lerp(EmergeStart, EmergeEnd, Smooth));
		UpdateBody(DeltaSeconds);
		if (Alpha >= 1.f)
		{
			bEmerging = false;
			SetActorEnableCollision(true);
		}
		return;
	}

	if (BiteAnimTime > 0.f)
	{
		BiteAnimTime = FMath::Max(0.f, BiteAnimTime - DeltaSeconds);
		const float Open = FMath::Sin((1.f - BiteAnimTime / 0.22f) * PI);
		if (MouthMesh)
		{
			MouthMesh->SetRelativeScale3D(FVector(0.055f, 0.135f + Open * 0.085f, 0.045f + Open * 0.030f));
		}
	}

	const float InputSizeSq = ForwardInput * ForwardInput + RightInput * RightInput;
	if (InputSizeSq > 0.01f && Controller)
	{
		const FRotator YawOnly(0.f, Controller->GetControlRotation().Yaw, 0.f);
		const FVector Forward = FRotationMatrix(YawOnly).GetUnitAxis(EAxis::X);
		const FVector Right = FRotationMatrix(YawOnly).GetUnitAxis(EAxis::Y);
		FVector Dir = Forward * ForwardInput + Right * RightInput;
		Dir.Z = 0.f;
		Dir.Normalize();

		AddMovementInput(Dir, 1.f);

		const FRotator Target(0.f, Dir.Rotation().Yaw, 0.f);
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), Target, DeltaSeconds, 9.f));
	}

	SnapToGround();

	// Keep the mouse pitch sane; the snake lives on the floor.
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		FRotator Rot = PC->GetControlRotation();
		Rot.Pitch = FMath::Clamp(Rot.Pitch, -65.f, 55.f);
		PC->SetControlRotation(Rot);
	}

	if (bEmerged && SnakeCapture)
	{
		const FVector Head = GetActorLocation() + FVector(0.f, 0.f, 12.f);
		const FRotator View = Controller ? Controller->GetControlRotation() : GetActorRotation();
		SnakeCapture->SetWorldLocation(Head + View.Vector() * 18.f);
		SnakeCapture->SetWorldRotation(View);
	}

	UpdateBody(DeltaSeconds);

	if (bEmerged && GetWorld()->GetTimeSeconds() > DebugLogTimer)
	{
		DebugLogTimer = GetWorld()->GetTimeSeconds() + 2.f;
		UE_LOG(LogTemp, Warning, TEXT("SNAKECAM pawn=%s pawnrot=%s ctrl=%s cam=%s camrot=%s cap=%s caprot=%s"),
			*GetActorLocation().ToCompactString(), *GetActorRotation().ToCompactString(),
			Controller ? *Controller->GetControlRotation().ToCompactString() : TEXT("none"),
			Camera ? *Camera->GetComponentLocation().ToCompactString() : TEXT("none"),
			Camera ? *Camera->GetComponentRotation().ToCompactString() : TEXT("none"),
			SnakeCapture ? *SnakeCapture->GetComponentLocation().ToCompactString() : TEXT("none"),
			SnakeCapture ? *SnakeCapture->GetComponentRotation().ToCompactString() : TEXT("none"));
	}
}

void ASnakePawn::SnapToGround()
{
	const FVector Loc = GetActorLocation();
	const FVector Start = Loc + FVector(0.f, 0.f, 10.f);
	const FVector End = Loc - FVector(0.f, 0.f, 600.f);

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SnakeGround), false, this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_WorldStatic, Params))
	{
		const float TargetZ = Hit.ImpactPoint.Z + HeadCollision->GetScaledSphereRadius() + 0.5f;
		const float NewZ = FMath::FInterpTo(Loc.Z, TargetZ, FMath::Min(0.05f, GetWorld()->GetDeltaSeconds()), 8.f);
		SetActorLocation(FVector(Loc.X, Loc.Y, NewZ));
	}
}

void ASnakePawn::UpdateBody(float DeltaSeconds)
{
	if (!bBodyInitialized && BodySegments.Num() > 0)
	{
		const FVector Forward = GetActorForwardVector();
		const FVector Loc = GetActorLocation();
		for (int32 i = 0; i < BodySegments.Num(); ++i)
		{
			if (BodySegments[i])
			{
				BodySegments[i]->SetWorldLocation(Loc - Forward * (i + 1) * BodySpacing);
			}
		}
		bBodyInitialized = true;
	}

	FVector Prev = GetActorLocation();
	for (UStaticMeshComponent* Seg : BodySegments)
	{
		if (!Seg)
		{
			continue;
		}

		const FVector Pos = Seg->GetComponentLocation();
		FVector Away = Pos - Prev;
		if (Away.SizeSquared() < 0.01f)
		{
			Away = -GetActorForwardVector();
		}
		Away.Normalize();

		const FVector Target = Prev + Away * BodySpacing;
		const FVector NewPos = FMath::VInterpTo(Pos, Target, DeltaSeconds, 26.f);
		FVector RestPos = NewPos;
		if (!bEmerging)
		{
			// The body is thinner than the head: lower it so the body rests on the
			// same surface instead of hanging 4.2 cm above the floor.
			const float RestZ = GetActorLocation().Z - 4.2f;
			RestPos.Z = FMath::FInterpTo(Pos.Z, RestZ, DeltaSeconds, 12.f);
		}
		Seg->SetWorldLocation(RestPos);

		const float ParentDist = FVector::Dist(RestPos, Prev);
		if (ParentDist > BodySpacing * 1.75f && GetWorld()->GetTimeSeconds() > NextBodyWarn)
		{
			NextBodyWarn = GetWorld()->GetTimeSeconds() + 5.f;
			UE_LOG(LogTemp, Warning, TEXT("SNAKE INVARIANT body discontinuity: expected<=%.1f cm actual=%.1f cm"),
				BodySpacing * 1.75f, ParentDist);
		}

		Prev = RestPos;
	}
}

void ASnakePawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis("MoveForward", this, &ASnakePawn::MoveForward);
	PlayerInputComponent->BindAxis("MoveRight", this, &ASnakePawn::MoveRight);
	PlayerInputComponent->BindAxis("Turn", this, &ASnakePawn::Turn);
	PlayerInputComponent->BindAxis("LookUp", this, &ASnakePawn::LookUp);
	PlayerInputComponent->BindAction("Bite", IE_Pressed, this, &ASnakePawn::Bite);
	PlayerInputComponent->BindAction("SlipAway", IE_Pressed, this, &ASnakePawn::SlipAway);
}

void ASnakePawn::MoveForward(float Value) { ForwardInput = Value; }
void ASnakePawn::MoveRight(float Value) { RightInput = Value; }
void ASnakePawn::Turn(float Value) { AddControllerYawInput(Value * 1.35f); }
void ASnakePawn::LookUp(float Value) { AddControllerPitchInput(Value * 1.1f); }

void ASnakePawn::Bite()
{
	if (BiteCooldown > 0.f)
	{
		return;
	}

	BiteCooldown = 0.55f;
	BiteAnimTime = 0.22f;

	FString Line;
	bool bHit = false;
	TActorIterator<ASnakeWorld> It(GetWorld());
	if (It)
	{
		bHit = (*It)->TryBite(GetActorLocation(), GetActorForwardVector(), Line);
	}

	if (bHit)
	{
		++BiteCount;
		BiteMessage = Line;
		BiteMessageUntil = GetWorld()->GetTimeSeconds() + 3.5f;
		ShowMessage(Line, 3.5f);
	}
	else
	{
		ShowMessage(TEXT("You bite the air. It does not scream."), 1.2f);
	}
}

void ASnakePawn::SlipAway()
{
	TActorIterator<ASnakeWorld> It(GetWorld());
	if (It)
	{
		(*It)->RequestSlipAway();
	}
}

void ASnakePawn::ShowMessage(const FString& Message, float Seconds)
{
	StatusMessage = Message;
	StatusMessageUntil = GetWorld() ? GetWorld()->GetTimeSeconds() + Seconds : Seconds;
}

FString ASnakePawn::GetStatusMessage() const
{
	if (!GetWorld() || GetWorld()->GetTimeSeconds() > StatusMessageUntil)
	{
		return FString();
	}
	return StatusMessage;
}

FString ASnakePawn::GetBiteMessage() const
{
	if (!GetWorld() || GetWorld()->GetTimeSeconds() > BiteMessageUntil)
	{
		return FString();
	}
	return BiteMessage;
}

void ASnakePawn::SetEmerged(bool bNewEmerged)
{
	bEmerged = bNewEmerged;
	if (SnakeCapture)
	{
		SnakeCapture->bCaptureEveryFrame = bEmerged;
	}
}

void ASnakePawn::BeginEmergence(const FVector& HeadStart, const FVector& HeadEnd)
{
	EmergeStart = HeadStart;
	EmergeEnd = HeadEnd;
	EmergeTime = 0.f;
	bEmerging = true;
	SetEmerged(true);
	SetActorLocation(EmergeStart);
	SetActorEnableCollision(false);
	ResetBody();
}

void ASnakePawn::EndEmergence()
{
	bEmerging = false;
	SetEmerged(false);
	SetActorEnableCollision(true);
}

void ASnakePawn::ResetBody()
{
	bBodyInitialized = false;
}
