#include "SnakeWorld.h"

#include "Components/LightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Engine/RectLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SnakePawn.h"
#include "Victim.h"
#include "SnakeCastRoster.h"
#include "SnakeFixtures.h"

static USoundWaveProcedural* MakeSewerDrone(UObject* Outer)
{
	const int32 Rate = 22050;
	const float Duration = 20.f;
	const int32 Num = (int32)(Rate * Duration);
	TArray<int16> Pcm;
	Pcm.SetNumUninitialized(Num);
	FRandomStream Rng(7);
	for (int32 i = 0; i < Num; ++i)
	{
		const float T = i / (float)Rate;
		const float S = 0.22f * FMath::Sin(2.f * PI * 43.f * T)
			+ 0.12f * FMath::Sin(2.f * PI * 61.f * T)
			+ 0.05f * Rng.FRandRange(-1.f, 1.f);
		Pcm[i] = (int16)(FMath::Clamp(S, -1.f, 1.f) * 30000.f);
	}
	USoundWaveProcedural* W = NewObject<USoundWaveProcedural>(Outer);
	W->SetSampleRate(Rate);
	W->NumChannels = 1;
	W->Duration = Duration;
	W->bLooping = true;
	W->QueueAudio((const uint8*)Pcm.GetData(), Pcm.Num() * sizeof(int16));
	return W;
}

ASnakeWorld::ASnakeWorld()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
}

UStaticMeshComponent* ASnakeWorld::MakePart(UStaticMesh* Mesh, const FVector& Location, const FRotator& Rotation,
	const FVector& Scale, const FLinearColor& Color, bool bCollision, const TCHAR* Surface)
{
	if (!Mesh)
	{
		return nullptr;
	}

	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
	Part->RegisterComponent();
	Part->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);
	Part->SetStaticMesh(Mesh);
	Part->SetWorldLocation(Location);
	Part->SetWorldRotation(Rotation);
	Part->SetWorldScale3D(Scale);
	Part->SetMobility(EComponentMobility::Movable);

	if (bCollision)
	{
		Part->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Part->SetCollisionResponseToAllChannels(ECR_Block);
	}
	else
	{
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	Part->SetCastShadow(true);

	const FString SurfacePath = FString::Printf(TEXT("/Game/SnakeSurface/%s.%s"), Surface, Surface);
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, *SurfacePath);
	if (!BaseMat)
	{
		BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}
	if (BaseMat)
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, this);
		if (MID)
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
			Part->SetMaterial(0, MID);
		}
	}

	Parts.Add(Part);
	return Part;
}

void ASnakeWorld::MakeSign(const FString& Text, const FVector& Location, const FRotator& Rotation, float Size,
	const FColor& Color)
{
	UTextRenderComponent* Sign = NewObject<UTextRenderComponent>(this);
	Sign->RegisterComponent();
	Sign->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);
	Sign->SetWorldLocation(Location);
	Sign->SetWorldRotation(Rotation);
	Sign->SetText(FText::FromString(Text));
	Sign->SetTextRenderColor(Color);
	Sign->SetWorldSize(Size);
	Sign->SetHorizontalAlignment(EHTA_Center);
	Sign->SetVerticalAlignment(EVRTA_TextCenter);
}

void ASnakeWorld::BeginPlay()
{
	Super::BeginPlay();

	BuildStreet();
	BuildSewer();
	BuildRooms();

	RoomRT = NewObject<UTextureRenderTarget2D>(this);
	RoomRT->RenderTargetFormat = RTF_RGBA8;
	RoomRT->InitAutoFormat(640, 720);
	RoomRT->ClearColor = FLinearColor::Black;
	RoomRT->UpdateResourceImmediate(true);

	RoomCapture = NewObject<USceneCaptureComponent2D>(this);
	RoomCapture->RegisterComponent();
	RoomCapture->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);
	RoomCapture->TextureTarget = RoomRT;
	RoomCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	RoomCapture->bCaptureEveryFrame = false;
	RoomCapture->bCaptureOnMovement = false;
	RoomCapture->FOVAngle = 75.f;
	for (UStaticMeshComponent* Part : OverviewOccluders)
	{
		RoomCapture->HideComponent(Part);
	}

	Snake = Cast<ASnakePawn>(GetWorld()->GetFirstPlayerController()
		? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr);

	if (Snake)
	{
		Snake->ShowMessage(TEXT("A new hunger. Follow the green light into the sewer."), 6.f);
	}

	if (USoundWaveProcedural* Drone = MakeSewerDrone(this))
	{
		UGameplayStatics::SpawnSound2D(this, Drone, 0.16f);
	}

	int32 ValidOpenings = 0;
	const int32 TotalVictims = UE_ARRAY_COUNT(SnakeCast);
	for (const FRoomRuntime& R : Rooms)
	{
		if (!R.Opening.IsNearlyZero()) ++ValidOpenings;
	}
	UE_LOG(LogTemp, Warning, TEXT("SNAKE INVARIANT rooms=%d openings=%d tunnels=%d authored_victims=%d"),
		Rooms.Num(), ValidOpenings, TunnelPoints.Num(), TotalVictims);
	if (ValidOpenings != Rooms.Num() || TunnelPoints.Num() != Rooms.Num() || TotalVictims < Rooms.Num())
	{
		UE_LOG(LogTemp, Warning, TEXT("SNAKE INVARIANT FAILED: expected %d openings/tunnels and >=%d victims"),
			Rooms.Num(), Rooms.Num());
	}
}

void ASnakeWorld::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	TransitionCooldown = FMath::Max(0.f, TransitionCooldown - DeltaSeconds);

	if (!Snake)
	{
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			Snake = Cast<ASnakePawn>(PC->GetPawn());
		}
	}
	if (!Snake)
	{
		return;
	}

	const FVector Loc = Snake->GetActorLocation();
	if (ReactionTime > 0.f && CurrentRoom == 1 && RoomCapture && ReactionSubject.IsValid())
	{
		ReactionTime -= DeltaSeconds;
		if (ReactionTime <= 0.f)
			for (auto* Part : OverviewOccluders) RoomCapture->HideComponent(Part);
		const FVector Eye = ReactionSubject->EyeCentre();
		const FVector Camera = Eye + ReactionSubject->GetActorForwardVector()*57.f + FVector(0,0,3);
		RoomCapture->SetWorldLocationAndRotation(ReactionTime > 0 ? Camera : Rooms[1].CamLoc,
			ReactionTime > 0 ? (Eye-FVector(0,0,6)-Camera).Rotation() : Rooms[1].CamRot);
	}

	if (CurrentRoom == -1)
	{
		if (FVector::Dist2D(Loc, GrateLocation) < 135.f)
		{
			EnterSewer();
		}
	}
	else if (CurrentRoom == -2 && TransitionCooldown <= 0.f)
	{
		if (bGameplayQARunning && GameplayQAStage == -1)
		{
			Snake->AddMovementInput(TunnelDirections[GameplayQARoom], 1.f);
		}
		for (int32 i = 0; i < TunnelPoints.Num(); ++i)
		{
			const FVector Offset = Loc - TunnelPoints[i];
			const FVector Direction = TunnelDirections[i];
			if (FVector::DotProduct(Offset, Direction) >= 0.f &&
				FMath::Abs(Offset.X * Direction.Y - Offset.Y * Direction.X) <= 52.f)
			{
				EnterRoom(TunnelRooms[i]);
				break;
			}
		}
	}
}

FString ASnakeWorld::GetRoomTitle() const
{
	if (CurrentRoom == -1) return TEXT("THE STREET");
	if (CurrentRoom == -2) return TEXT("THE SEWER");
	if (Rooms.IsValidIndex(CurrentRoom)) return Rooms[CurrentRoom].Title;
	return FString();
}

FString ASnakeWorld::GetPrompt() const
{
	if (Snake && Snake->IsHolding()) return FString();
	if (CurrentRoom >= 0 && Rooms.IsValidIndex(CurrentRoom) && Snake)
	{
		if (FVector::Dist2D(Snake->GetActorLocation(), Rooms[CurrentRoom].Opening) < 230.f)
		{
			return TEXT("E  —  slip back into the dark");
		}
	}
	return FString();
}

FString ASnakeWorld::GetObjective() const
{
	if (bComplete)
	{
		return FString::Printf(TEXT("ALL %d ROOMS ARE YOURS."), Rooms.Num());
	}
	return FString::Printf(TEXT("BITE IN ALL %d ROOMS   %d / %d"), Rooms.Num(), GetVisitedCount(), Rooms.Num());
}

int32 ASnakeWorld::GetVisitedCount() const
{
	int32 Count = 0;
	for (const FRoomRuntime& R : Rooms)
	{
		if (R.bBitten) ++Count;
	}
	return Count;
}

void ASnakeWorld::EnterSewer()
{
	ReleaseRoomCast();
	CurrentRoom = -2;
	TransitionCooldown = 2.5f;
	if (RoomCapture) RoomCapture->bCaptureEveryFrame = false;

	if (Snake)
	{
		Snake->EndEmergence();
		Snake->SetActorLocation(SewerStart);
		Snake->ResetBody();
		if (AController* C = Snake->GetController())
		{
			C->SetControlRotation(FRotator(-10.f, 0.f, 0.f));
		}
		Snake->ShowMessage(TEXT("Slither into a pipe to enter a room."), 4.f);
	}
}

void ASnakeWorld::EnterRoom(int32 Index)
{
	if (!Rooms.IsValidIndex(Index) || !Snake)
	{
		return;
	}

	ReleaseRoomCast();
	CurrentRoom = Index;
	SpawnRoomCast(Index);
	TransitionCooldown = 5.f;

	const FRoomRuntime& R = Rooms[Index];
	const bool bRaised = R.Opening.Z - R.Center.Z > 30.f;
	// Fixture front half-depths match the authored shells. Route always exits
	// toward +Y, out of the wall and into the room, then draws the tail clear.
	const float FrontExtent = Index == 0 ? 31.f : (Index == 5 ? 40.f : 25.f);
	// The shower's tray is a raised floor; the other floor drains are at room Z.
	const float SupportFloorZ = R.Center.Z + (Index == 2 ? 10.f : 0.f);
	Snake->BeginFixtureEmergence(R.Opening, SupportFloorZ, FrontExtent, bRaised);
	if (AController* C = Snake->GetController())
	{
		C->SetControlRotation(FRotator(Index == 1 ? 23.f : -14.f, 90.f, 0.f));
	}
	Snake->ShowMessage(Index == 1 ? FString(TEXT("Priya and her husband Ravi are making dinner.")) :
		FString::Printf(TEXT("%s.  Something is in here with you."), *R.Title), 3.f);

	for (AVictim* V : Rooms[Index].Victims)
	{
		if (V) V->Panic();
	}

	if (RoomCapture)
	{
		RoomCapture->SetWorldLocation(R.CamLoc);
		RoomCapture->SetWorldRotation(R.CamRot);
		RoomCapture->bCaptureEveryFrame = true;
		if (Index==1 && FParse::Param(FCommandLine::Get(),TEXT("SnakeKitchenCheck")))
		{
			RoomCapture->SetWorldLocationAndRotation(R.Center+FVector(215,-85,165),FRotator(-8,0,0));
			FTimerHandle Detail;
			GetWorldTimerManager().SetTimer(Detail,FTimerDelegate::CreateWeakLambda(this,[this]{
				if (CurrentRoom==1) RoomCapture->SetWorldLocationAndRotation(Rooms[1].CamLoc,Rooms[1].CamRot);
			}),3.4f,false);
		}
	}
}

bool ASnakeWorld::RequestSlipAway()
{
	if (Snake && Snake->IsHolding()) return false;
	if (CurrentRoom < 0 || !Snake || !Rooms.IsValidIndex(CurrentRoom))
	{
		return false;
	}

	if (FVector::Dist2D(Snake->GetActorLocation(), Rooms[CurrentRoom].Opening) > 230.f)
	{
		Snake->ShowMessage(TEXT("Get back to the opening.  E does nothing in the middle of the room."), 2.5f);
		return false;
	}

	ReleaseRoomCast();
	CurrentRoom = -2;
	TransitionCooldown = 2.5f;
	if (RoomCapture) RoomCapture->bCaptureEveryFrame = false;

	Snake->EndEmergence();
	Snake->SetActorLocation(SewerStart);
	Snake->ResetBody();
	if (AController* C = Snake->GetController())
	{
		C->SetControlRotation(FRotator(-10.f, 0.f, 0.f));
	}
	Snake->ShowMessage(TEXT("You slip back into the dark. The screaming does not stop."), 3.5f);
	return true;
}

AVictim* ASnakeWorld::FindBiteTarget(const FVector& HeadLocation, const FVector& Forward) const
{
	if (CurrentRoom < 0 || !Rooms.IsValidIndex(CurrentRoom) || !Snake || Snake->IsHolding())
	{
		return nullptr;
	}

	AVictim* Best = nullptr;
	float BestScore = BIG_NUMBER;

	for (AVictim* V : Rooms[CurrentRoom].Victims)
	{
		if (!IsValid(V))
		{
			continue;
		}
		const FVector To = V->GetActorLocation() - HeadLocation;
		const float D = To.Size();
		if (D > 245.f)
		{
			continue;
		}
		const float Facing = FVector::DotProduct(Forward.GetSafeNormal2D(), To.GetSafeNormal2D());
		const float Score = D + 450.f * (1.f - Facing);
		if (Facing < .71f || Score >= BestScore)
		{
			continue;
		}
		Best = V;
		BestScore = Score;
	}
	return Best;
}

bool ASnakeWorld::TryBite(const FVector& HeadLocation, const FVector& Forward, FString& OutLine)
{
	AVictim* Best = FindBiteTarget(HeadLocation, Forward);
	if (!Best)
	{
		return false;
	}

	Best->GetBitten();
	Snake->Latch(Best);
	if (CurrentRoom == 1 && RoomCapture)
	{
		ReactionSubject = Best;
		ReactionTime = 1.45f;
		RoomCapture->ClearHiddenComponents();
	}
	Rooms[CurrentRoom].bBitten = true;
	OutLine = Best->GetBiteLine();

	if (GetVisitedCount() >= Rooms.Num() && !bComplete)
	{
		bComplete = true;
		if (Snake)
		{
			Snake->ShowMessage(FString::Printf(TEXT("ALL %d ROOMS. THE BUILDING IS YOURS."), Rooms.Num()), 10.f);
		}
	}
	return true;
}

void ASnakeWorld::SpawnVictim(int32 RoomIndex, const FVector& Home, float Yaw, const FString& Name,
	const FString& BitePart, const FString& BiteLine, bool bFemale, const FLinearColor& Shirt)
{
	if (!Rooms.IsValidIndex(RoomIndex))
	{
		return;
	}

	const FTransform Transform(FRotator(0.f, Yaw, 0.f), Home);
	AVictim* V = GetWorld()->SpawnActorDeferred<AVictim>(AVictim::StaticClass(), Transform, this, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!V)
	{
		return;
	}
	V->Configure(Name, BitePart, BiteLine, Home, FRotator(0.f, Yaw, 0.f), bFemale, Shirt);
	V->SetRoomCenter(Rooms[RoomIndex].Center);
	V->FinishSpawning(Transform);
	if (BittenCharacters.Contains(Name)) V->RestoreBittenState();
	AllVictims.Add(V);
	Rooms[RoomIndex].Victims.Add(V);
}

void ASnakeWorld::BuildStreet()
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	const FLinearColor Asphalt(0.018f, 0.019f, 0.022f);
	const FLinearColor Concrete(0.10f, 0.10f, 0.095f);
	const FLinearColor Brick(0.085f, 0.038f, 0.028f);
	const FLinearColor Grate(0.012f, 0.014f, 0.012f);
	const FLinearColor Window(0.95f, 0.62f, 0.20f);

	MakePart(Cube, FVector(0.f, 0.f, -12.f), FRotator::ZeroRotator, FVector(60.f, 60.f, 0.24f), Asphalt);
	MakePart(Cube, FVector(0.f, 700.f, -2.f), FRotator::ZeroRotator, FVector(60.f, 6.f, 0.20f), Concrete);
	MakePart(Cube, FVector(0.f, 1060.f, 220.f), FRotator::ZeroRotator, FVector(60.f, 0.5f, 4.4f), Brick);

	for (int32 i = -5; i <= 5; ++i)
	{
		MakePart(Cube, FVector(i * 460.f, 1055.f, 260.f), FRotator::ZeroRotator,
			FVector(1.3f, 0.08f, 1.2f), Window);
	}

	// The grate.
	const FVector GrateCenter(620.f, 0.f, 1.5f);
	MakePart(Cube, GrateCenter - FVector(0.f, 0.f, 8.f), FRotator::ZeroRotator,
		FVector(1.7f, 1.2f, 0.16f), FLinearColor(0.004f, 0.005f, 0.004f), false);
	for (int32 i = -3; i <= 3; ++i)
	{
		MakePart(Cube, GrateCenter + FVector(0.f, i * 22.f, 0.f), FRotator::ZeroRotator,
			FVector(1.5f, 0.09f, 0.05f), Grate, false);
	}

	MakeSign(TEXT("SEWER"), FVector(585.f, 0.f, 92.f), FRotator(0.f, 180.f, 0.f), 34.f, FColor(150, 230, 130));

	// A car, because a street needs a car.
	MakePart(Cube, FVector(260.f, 420.f, 62.f), FRotator::ZeroRotator, FVector(3.6f, 1.7f, 0.75f),
		FLinearColor(0.12f, 0.05f, 0.05f));
	MakePart(Cube, FVector(240.f, 420.f, 132.f), FRotator::ZeroRotator, FVector(1.7f, 1.5f, 0.62f),
		FLinearColor(0.05f, 0.06f, 0.08f));
	for (int32 i = 0; i < 4; ++i)
	{
		const float X = 260.f + (i < 2 ? -110.f : 110.f);
		const float Y = 420.f + (i % 2 == 0 ? -75.f : 75.f);
		MakePart(Cylinder, FVector(X, Y, 28.f), FRotator(0.f, 0.f, 90.f), FVector(0.32f, 0.32f, 0.16f),
			FLinearColor(0.01f, 0.01f, 0.01f));
	}

	// Dumpster and bags.
	MakePart(Cube, FVector(520.f, -360.f, 60.f), FRotator(0.f, 12.f, 0.f), FVector(1.8f, 1.0f, 1.2f),
		FLinearColor(0.02f, 0.09f, 0.04f));
	MakePart(Sphere, FVector(430.f, -300.f, 30.f), FRotator::ZeroRotator, FVector(0.30f, 0.30f, 0.22f),
		FLinearColor(0.02f, 0.02f, 0.02f));
	MakePart(Sphere, FVector(390.f, -330.f, 24.f), FRotator::ZeroRotator, FVector(0.24f, 0.24f, 0.18f),
		FLinearColor(0.03f, 0.03f, 0.03f));

	// Street lamp.
	MakePart(Cylinder, FVector(500.f, 260.f, 190.f), FRotator::ZeroRotator,
		FVector(0.12f, 0.12f, 3.8f), FLinearColor(0.05f, 0.05f, 0.055f));
	APointLight* Lamp = GetWorld()->SpawnActor<APointLight>(APointLight::StaticClass(),
		FVector(500.f, 260.f, 385.f), FRotator::ZeroRotator);
	if (Lamp)
	{
		Lamp->SetMobility(EComponentMobility::Movable);
		Lamp->GetLightComponent()->SetIntensity(30000.f);
		Lamp->GetLightComponent()->SetLightColor(FLinearColor(1.f, 0.72f, 0.40f));
		if (UPointLightComponent* PLC = Cast<UPointLightComponent>(Lamp->GetLightComponent()))
		{
			PLC->SetAttenuationRadius(2400.f);
		}
	}

	APointLight* GrateLight = GetWorld()->SpawnActor<APointLight>(APointLight::StaticClass(),
		FVector(620.f, 0.f, 60.f), FRotator::ZeroRotator);
	if (GrateLight)
	{
		GrateLight->SetMobility(EComponentMobility::Movable);
		GrateLight->GetLightComponent()->SetIntensity(9000.f);
		GrateLight->GetLightComponent()->SetLightColor(FLinearColor(0.25f, 0.60f, 0.30f));
		if (UPointLightComponent* GLC = Cast<UPointLightComponent>(GrateLight->GetLightComponent()))
		{
			GLC->SetAttenuationRadius(1100.f);
		}
	}

	ADirectionalLight* Moon = GetWorld()->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(),
		FVector::ZeroVector, FRotator(-38.f, 28.f, 0.f));
	if (Moon)
	{
		Moon->SetMobility(EComponentMobility::Movable);
		Moon->GetLightComponent()->SetIntensity(3.2f);
		Moon->GetLightComponent()->SetLightColor(FLinearColor(0.45f, 0.58f, 0.85f));
	}

	APointLight* Fill = GetWorld()->SpawnActor<APointLight>(APointLight::StaticClass(),
		FVector(300.f, 0.f, 900.f), FRotator::ZeroRotator);
	if (Fill)
	{
		Fill->SetMobility(EComponentMobility::Movable);
		Fill->GetLightComponent()->SetIntensity(24000.f);
		Fill->GetLightComponent()->SetLightColor(FLinearColor(0.35f, 0.45f, 0.70f));
		if (UPointLightComponent* FLC = Cast<UPointLightComponent>(Fill->GetLightComponent()))
		{
			FLC->SetAttenuationRadius(4500.f);
		}
	}
}

void ASnakeWorld::BuildSewer()
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	const FVector Hub(5000.f, 0.f, 0.f);
	const FLinearColor Wall(0.115f, 0.145f, 0.125f);
	const FLinearColor Floor(0.16f, 0.18f, 0.16f);
	const FLinearColor Water(0.055f, 0.14f, 0.12f);
	const FLinearColor Pipe(0.10f, 0.10f, 0.09f);
	const FLinearColor Glow(0.20f, 0.85f, 0.45f);

	// One continuous collision slab; the channel is its exposed centre. No
	// overlapping water plane can obscure the snake at low camera angles.
	MakePart(Cube, Hub + FVector(0.f, 0.f, -12.f), FRotator::ZeroRotator, FVector(34.f, 10.f, 0.24f), Water);
	MakePart(Cube, Hub + FVector(0.f, 0.f, 375.f), FRotator::ZeroRotator, FVector(34.f, 10.f, 0.3f), Wall);
	MakePart(Cube, Hub + FVector(-1700.f, 0.f, 180.f), FRotator::ZeroRotator, FVector(0.4f, 10.f, 3.6f), Wall);

	// Long pipes along both walls.
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		MakePart(Cube, Hub + FVector(0.f, Side * 315.f, -9.95f), FRotator::ZeroRotator,
			FVector(34.f, 3.7f, .2f), Floor, false);
		// Flush coping gives a sense of travel even when looking straight at the channel.
		for (int32 Tile = 0; Tile < 33; ++Tile)
		{
			MakePart(Cube, Hub + FVector(-1600.f + Tile * 100.f, Side * 138.f, .05f),
				FRotator::ZeroRotator, FVector(.985f,.16f,.001f), FLinearColor(.32f,.34f,.29f), false);
		}
		MakePart(Cylinder, Hub + FVector(0.f, Side * 440.f, 300.f), FRotator(90.f, 0.f, 0.f),
			FVector(0.28f, 0.28f, 33.f), Pipe, false);
		MakePart(Cylinder, Hub + FVector(0.f, Side * 440.f, 335.f), FRotator(90.f, 0.f, 0.f),
			FVector(0.16f, 0.16f, 33.f), Pipe, false);
	}

	const TCHAR* ShortNames[9] = {
		TEXT("TOILET"), TEXT("KITCHEN"), TEXT("SHOWER"), TEXT("LOCKER ROOM"),
		TEXT("RESTAURANT"), TEXT("HOTEL BATH"), TEXT("HOSPITAL"), TEXT("OFFICE"), TEXT("MORGUE")
	};

	struct FMouth { float X; float Side; int32 Room; };
	const FMouth Mouths[9] = {
		{4100.f,  1.f, 0}, {4100.f, -1.f, 1},
		{4800.f,  1.f, 2}, {4800.f, -1.f, 3},
		{5500.f,  1.f, 4}, {5500.f, -1.f, 5},
		{6200.f,  1.f, 6}, {6200.f, -1.f, 7},
		{6700.f,  0.f, 8}
	};

	// Build only the spans between openings. No hidden collision plane across a mouth.
	for (float Side : {-1.f, 1.f})
	{
		float Start = 3300.f;
		auto Span = [&](float End)
		{
			MakePart(Cube, FVector((Start + End) / 2.f, Side * 500.f, 180.f), FRotator::ZeroRotator,
				FVector((End - Start) / 100.f, .4f, 3.6f), Wall);
		};
		for (const FMouth& M : Mouths)
		{
			if (M.Side != Side) continue;
			Span(M.X - 64.f);
			Start = M.X + 64.f;
		}
		Span(6700.f);
		MakePart(Cube, FVector(6700.f, Side * 282.f, 180.f), FRotator::ZeroRotator, FVector(.4f, 4.36f, 3.6f), Wall);
	}

	UMaterialInterface* Concrete = FixtureMaterial(TEXT("M_Plaster"), Wall);
	UMaterialInterface* Iron = FixtureMaterial(TEXT("M_Ceramic"), FLinearColor(.19f,.16f,.13f));
	UMaterialInterface* Seal = FixtureMaterial(TEXT("M_Plaster"), Glow);
	for (const FMouth& M : Mouths)
	{
		const bool bEnd = (M.Side == 0.f);
		const FVector MouthLoc(M.X, M.Side * 500.f, 0.f);
		const FVector Inward = bEnd ? FVector::ForwardVector : FVector(0, M.Side, 0);
		const FRotator Axis = Inward.Rotation();
		auto Block = [&](FVector Offset, FVector Size, FLinearColor Color, bool Solid = true)
		{
			MakePart(Cube, MouthLoc + Axis.RotateVector(Offset), Axis, Size / 100.f, Color, Solid);
		};
		Block({0,0,230}, {40,128,260}, Wall);
		Block({210,0,-12}, {420,128,24}, Water);
		Block({420,0,50}, {20,128,100}, Wall);
		const FVector Centre = MouthLoc + FVector(0,0,36);
		SnakeFixtures::SewerPipe(this, Root, Centre, Inward, Concrete, Iron, Seal);
		for (int32 Bolt = 0; Bolt < 12; ++Bolt)
		{
			const float Angle = Bolt * PI / 6.f;
			const FVector Offset(-42.f, 61.f * FMath::Cos(Angle), 61.f * FMath::Sin(Angle));
			if (Offset.Z < -34.f) continue;
			MakePart(Cylinder, Centre + Axis.RotateVector(Offset), FRotator(90,Axis.Yaw,0),
				FVector(.038,.038,.035), FLinearColor(.39f,.35f,.28f), false);
		}

		const FRotator SignRot(0.f, bEnd ? 180.f : (M.Side > 0.f ? -90.f : 90.f), 0.f);
		MakeSign(ShortNames[M.Room],
			MouthLoc - Inward * 28.f + FVector(0,0,139),
			SignRot, 26.f, FColor(120, 230, 130));

		TunnelPoints.Add(MouthLoc + Inward * 50.f);
		TunnelDirections.Add(Inward);
		TunnelRooms.Add(M.Room);

		APointLight* PL = GetWorld()->SpawnActor<APointLight>(APointLight::StaticClass(),
			MouthLoc + Inward * 50.f + FVector(0,0,62), FRotator::ZeroRotator);
		if (PL)
		{
			PL->SetMobility(EComponentMobility::Movable);
			PL->GetLightComponent()->SetIntensity(420.f);
			PL->GetLightComponent()->SetLightColor(FLinearColor(0.20f, 0.80f, 0.40f));
			if (UPointLightComponent* PLC = Cast<UPointLightComponent>(PL->GetLightComponent()))
			{
				PLC->SetAttenuationRadius(650.f);
			}
		}
	}

	for (int32 i = 0; i < 6; ++i)
	{
		APointLight* PL = GetWorld()->SpawnActor<APointLight>(APointLight::StaticClass(),
			Hub + FVector(-1400.f + i * 560.f, 0.f, 310.f), FRotator::ZeroRotator);
		if (PL)
		{
			PL->SetMobility(EComponentMobility::Movable);
			PL->GetLightComponent()->SetIntensity(14500.f);
			PL->GetLightComponent()->SetLightColor(FLinearColor(0.54f, 0.78f, 0.70f));
			PL->GetLightComponent()->SetCastShadows(false);
			if (UPointLightComponent* PLC = Cast<UPointLightComponent>(PL->GetLightComponent()))
			{
				PLC->SetAttenuationRadius(900.f);
			}
		}
	}
}

void ASnakeWorld::BuildRooms()
{
	const int32 Count = 9;
	Rooms.SetNum(Count);

	for (int32 i = 0; i < Count; ++i)
	{
		Rooms[i].Center = FVector(9000.f + i * 4000.f, 0.f, 0.f);
		Rooms[i].bBitten = false;
	}

	BuildRoom(0, 0, TEXT("toilet"), TEXT("THE TOILET"), TEXT("ass"),
		TEXT("You bite him right in the ass. He shrieks."),
		FLinearColor(0.20f, 0.28f, 0.22f), FLinearColor(0.38f, 0.42f, 0.36f), FLinearColor(0.55f, 0.85f, 0.60f));

	BuildRoom(1, 1, TEXT("kitchen"), TEXT("PRIYA & RAVI'S KITCHEN"), TEXT("ankle"),
		TEXT("Dinner is interrupted."),
		FLinearColor(0.20f, 0.13f, 0.08f), FLinearColor(0.42f, 0.36f, 0.26f), FLinearColor(1.00f, 0.68f, 0.30f));

	BuildRoom(2, 2, TEXT("shower"), TEXT("THE SHOWER"), TEXT("calf"),
		TEXT("You bite a soapy calf. The scream is enormous."),
		FLinearColor(0.10f, 0.18f, 0.24f), FLinearColor(0.22f, 0.38f, 0.46f), FLinearColor(0.35f, 0.75f, 1.00f));

	BuildRoom(3, 3, TEXT("locker"), TEXT("THE LOCKER ROOM"), TEXT("ankle"),
		TEXT("You bite a schoolboy's ankle. The room explodes."),
		FLinearColor(0.07f, 0.13f, 0.10f), FLinearColor(0.10f, 0.24f, 0.18f), FLinearColor(0.30f, 0.85f, 0.50f));

	BuildRoom(4, 4, TEXT("restaurant"), TEXT("THE RESTAURANT KITCHEN"), TEXT("nose"),
		TEXT("The chef's nose was right there. You take it."),
		FLinearColor(0.10f, 0.10f, 0.11f), FLinearColor(0.32f, 0.33f, 0.35f), FLinearColor(1.00f, 0.45f, 0.18f));

	BuildRoom(5, 5, TEXT("hotel"), TEXT("THE HOTEL BATHROOM"), TEXT("toe"),
		TEXT("You bite a hotel guest's toe. The water goes everywhere."),
		FLinearColor(0.30f, 0.26f, 0.20f), FLinearColor(0.48f, 0.44f, 0.36f), FLinearColor(1.00f, 0.78f, 0.42f));

	BuildRoom(6, 6, TEXT("hospital"), TEXT("THE HOSPITAL WASHROOM"), TEXT("hand"),
		TEXT("You bite the nurse's hand. She does not drop the chart."),
		FLinearColor(0.34f, 0.38f, 0.38f), FLinearColor(0.58f, 0.62f, 0.60f), FLinearColor(0.55f, 0.85f, 1.00f));

	BuildRoom(7, 7, TEXT("office"), TEXT("THE OFFICE BREAK ROOM"), TEXT("ear"),
		TEXT("You bite the intern's ear. The coffee machine is still running."),
		FLinearColor(0.15f, 0.14f, 0.12f), FLinearColor(0.35f, 0.32f, 0.27f), FLinearColor(0.75f, 0.85f, 0.40f));

	BuildRoom(8, 8, TEXT("morgue"), TEXT("THE MORGUE"), TEXT("hand"),
		TEXT("You bite the mortician's hand. The morgue is suddenly very loud."),
		FLinearColor(0.20f, 0.24f, 0.25f), FLinearColor(0.42f, 0.46f, 0.46f), FLinearColor(0.55f, 0.85f, 0.90f));
}

void ASnakeWorld::BuildRoom(int32 Index, int32 Type, const FString& Key, const FString& Title,
	const FString& BitePart, const FString& BiteLine, const FLinearColor& FloorColor,
	const FLinearColor& WallColor, const FLinearColor& AccentColor)
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));

	const FVector C = Rooms[Index].Center;
	Rooms[Index].Key = Key;
	Rooms[Index].Title = Title;
	Rooms[Index].BitePart = BitePart;
	Rooms[Index].BiteLine = BiteLine;

	// Shell.
	MakePart(Cube, C + FVector(0.f, 0.f, -10.f), FRotator::ZeroRotator, FVector(8.2f, 8.2f, 0.2f), FloorColor, true, TEXT("M_Ceramic"));
	OverviewOccluders.Add(MakePart(Cube, C + FVector(0.f, 0.f, 330.f), FRotator::ZeroRotator, FVector(8.2f, 8.2f, 0.2f), WallColor));
	MakePart(Cube, C + FVector(-410.f, 0.f, 160.f), FRotator::ZeroRotator, FVector(0.2f, 8.2f, 3.3f), WallColor);
	MakePart(Cube, C + FVector(410.f, 0.f, 160.f), FRotator::ZeroRotator, FVector(0.2f, 8.2f, 3.3f), WallColor);
	MakePart(Cube, C + FVector(0.f, -410.f, 160.f), FRotator::ZeroRotator, FVector(8.2f, 0.2f, 3.3f), WallColor);
	OverviewOccluders.Add(MakePart(Cube, C + FVector(0.f, 410.f, 160.f), FRotator::ZeroRotator, FVector(8.2f, 0.2f, 3.3f), WallColor));

	// Accent strip and a couple of tiles for scale.
	MakePart(Cube, C + FVector(0.f, -404.f, 40.f), FRotator::ZeroRotator, FVector(8.0f, 0.03f, 0.12f), AccentColor, false);

	BuildFixture(Type, C, AccentColor, WallColor);
	DressRoom(Type, C, AccentColor, WallColor);
	if (Type == 1) DressKitchen(C);

	// Elevated cutaway keeps the full playable floor in view. Only this capture
	// hides the ceiling/near wall; the snake still sees and collides with both.
	Rooms[Index].CamLoc = C + FVector(0.f, 600.f, 780.f);
	Rooms[Index].CamRot = (C + FVector(0.f, -40.f, 60.f) - Rooms[Index].CamLoc).Rotation();

	// Broad practical ceiling source: neutral skin and soft shadows, not a colored
	// point source at face height. Rect lights face along local +X.
	ARectLight* L = GetWorld()->SpawnActor<ARectLight>(ARectLight::StaticClass(),
		C + FVector(0.f, -70.f, 310.f), FRotator(-90.f, 0.f, 0.f));
	if (L)
	{
		L->SetMobility(EComponentMobility::Movable);
		L->GetLightComponent()->SetIntensity(12000.f);
		L->GetLightComponent()->SetLightColor(FLinearColor(1.f, 0.91f, 0.79f));
		if (URectLightComponent* PLC = Cast<URectLightComponent>(L->GetLightComponent()))
		{
			PLC->SetAttenuationRadius(1100.f);
			PLC->SetSourceWidth(140.f);
			PLC->SetSourceHeight(65.f);
		}
	}

	APointLight* Fill = GetWorld()->SpawnActor<APointLight>(APointLight::StaticClass(),
		C + FVector(0.f, 250.f, 220.f), FRotator::ZeroRotator);
	if (Fill)
	{
		Fill->SetMobility(EComponentMobility::Movable);
		Fill->GetLightComponent()->SetIntensity(8000.f);
		Fill->GetLightComponent()->SetLightColor(FLinearColor(0.78f, 0.85f, 1.f));
		Fill->GetLightComponent()->SetCastShadows(false);
		if (UPointLightComponent* FLC = Cast<UPointLightComponent>(Fill->GetLightComponent()))
		{
			FLC->SetAttenuationRadius(1000.f);
		}
	}
	// Broad wall bounce near the fixture keeps faces readable from the low
	// animal camera without adding another hard shadow or a saturated spotlight.
	const FVector BouncePos = C + FVector(-210.f, -310.f, 190.f);
	ARectLight* Bounce = GetWorld()->SpawnActor<ARectLight>(BouncePos,
		(C + FVector(0.f, -100.f, 110.f) - BouncePos).Rotation());
	if (Bounce)
	{
		Bounce->SetMobility(EComponentMobility::Movable);
		URectLightComponent* BLC = CastChecked<URectLightComponent>(Bounce->GetLightComponent());
		BLC->SetIntensity(3500.f);
		BLC->SetSourceWidth(180.f);
		BLC->SetSourceHeight(120.f);
		BLC->SetAttenuationRadius(1000.f);
		BLC->SetCastShadows(false);
		BLC->SetLightColor(FLinearColor(1.f, .96f, .89f));
	}

}

void ASnakeWorld::SpawnRoomCast(int32 Index)
{
	// Keep only the visited room's high-detail people resident. Loading all
	// MetaHumans in the sewer wastes memory and animation work for invisible rooms.
	const FRoomRuntime& Room = Rooms[Index];
	for (const FSnakeCastEntry& Person : SnakeCast)
	{
		if (Person.Room != Index) continue;
		FString Reaction = FString::Printf(TEXT("You bite %s's %s. They recoil and retreat."), Person.Name, *Room.BitePart);
		if (Index == 1) Reaction = Person.bFemale ? TEXT("Priya: Holy palak paneer!") : TEXT("Ravi: My goodness me!");
		SpawnVictim(Index, Room.Center + Person.Offset, Person.Yaw, Person.Name, Room.BitePart, Reaction, Person.bFemale, Person.Shirt);
	}
	UE_LOG(LogTemp, Display, TEXT("SNAKE CAST room=%d live_people=%d"), Index, Rooms[Index].Victims.Num());
}

void ASnakeWorld::ReleaseRoomCast()
{
	if (Snake && Snake->IsHolding()) Snake->ReleaseBite();
	if (ReactionTime > 0.f && RoomCapture)
		for (auto* Part : OverviewOccluders) RoomCapture->HideComponent(Part);
	ReactionTime = 0.f;
	ReactionSubject.Reset();
	if (!Rooms.IsValidIndex(CurrentRoom)) return;
	for (AVictim* Victim : Rooms[CurrentRoom].Victims)
	{
		if (!Victim) continue;
		if (Victim->IsBitten()) BittenCharacters.Add(Victim->GetVictimName());
		Victim->Destroy();
	}
	Rooms[CurrentRoom].Victims.Reset();
	AllVictims.Reset();
	if (GEngine) GEngine->ForceGarbageCollection(false);
}

UMaterialInterface* ASnakeWorld::FixtureMaterial(const TCHAR* Name, const FLinearColor& Color)
{
	const FString Path = FString::Printf(TEXT("/Game/SnakeSurface/%s.%s"), Name, Name);
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, *Path);
	if (!Base) Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, this);
	Mat->SetVectorParameterValue(TEXT("Color"), Color);
	return Mat;
}

void ASnakeWorld::BuildFixture(int32 Type, const FVector& C, const FLinearColor& Accent, const FLinearColor& Wall)
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	const FLinearColor White(0.72f, 0.72f, 0.68f);
	const FLinearColor Dark(0.015f, 0.018f, 0.016f);
	const FLinearColor Steel(0.28f, 0.29f, 0.31f);
	const FLinearColor Wood(0.16f, 0.10f, 0.055f);

	int32 Index = INDEX_NONE;
	for (int32 i = 0; i < Rooms.Num(); ++i)
	{
		if (Rooms[i].Center.Equals(C, 1.f)) { Index = i; break; }
	}
	if (Index == INDEX_NONE) return;
	UMaterialInterface* Ceramic = FixtureMaterial(TEXT("M_Ceramic"), White);
	UMaterialInterface* Metal = FixtureMaterial(TEXT("M_Steel"), Steel);
	bool bHollowFixture = false;

	switch (Type)
	{
	case 0: // toilet
		MakePart(Cube, C + FVector(0.f, -310.f, 66.f), FRotator::ZeroRotator, FVector(0.43f, 0.20f, 0.48f), White, true, TEXT("M_Ceramic"));
		Rooms[Index].Opening = SnakeFixtures::Toilet(this, Root, C + FVector(0, -270, 0), Ceramic, Ceramic).EmergencePoint;
		bHollowFixture = true;
		break;

	case 1: // kitchen sink
		MakePart(Cube, C + FVector(0.f, -350.f, 30.f), FRotator::ZeroRotator, FVector(3.4f, 0.74f, 0.60f), Wood, true, TEXT("M_Wood"));
		for (int32 Side : {-1, 1})
			MakePart(Cube, C + FVector(Side * 104.f, -350.f, 76.f), FRotator::ZeroRotator, FVector(1.32f, .74f, .32f), Wood, true, TEXT("M_Wood"));
		MakePart(Cylinder, C + FVector(0.f, -385.f, 120.f), FRotator::ZeroRotator, FVector(0.035f, 0.035f, 0.35f), Steel, true, TEXT("M_Steel"));
		MakePart(Cylinder, C + FVector(0.f, -355.f, 145.f), FRotator(0.f, 0.f, 90.f), FVector(0.030f, 0.030f, 0.16f), Steel, true, TEXT("M_Steel"));
		MakePart(Cube, C + FVector(0.f, -395.f, 220.f), FRotator::ZeroRotator, FVector(3.0f, 0.28f, 1.0f), Wood, true, TEXT("M_Wood"));
		MakePart(Cube, C + FVector(0.f, -390.f, 275.f), FRotator::ZeroRotator, FVector(3.0f, 0.22f, 0.5f), Wood, true, TEXT("M_Wood"));
		Rooms[Index].Opening = SnakeFixtures::Sink(this, Root, C + FVector(0, -340, 92), Ceramic, Metal).EmergencePoint;
		bHollowFixture = true;
		break;

	case 2: // shower
		MakePart(Cube, C + FVector(180.f, -220.f, 5.f), FRotator::ZeroRotator, FVector(2.4f, 2.4f, 0.1f), FLinearColor(0.30f, 0.42f, 0.48f));
		MakePart(Cube, C + FVector(300.f, -220.f, 120.f), FRotator::ZeroRotator, FVector(0.08f, 2.4f, 2.4f), FLinearColor(0.22f, 0.40f, 0.48f));
		MakePart(Cube, C + FVector(180.f, -340.f, 120.f), FRotator::ZeroRotator, FVector(2.4f, 0.08f, 2.4f), FLinearColor(0.22f, 0.40f, 0.48f));
		MakePart(Cylinder, C + FVector(180.f, -330.f, 235.f), FRotator(0.f, 0.f, 0.f), FVector(0.04f, 0.04f, 0.16f), Steel, true, TEXT("M_Steel"));
		MakePart(Cylinder, C + FVector(180.f, -300.f, 245.f), FRotator(0.f, 0.f, 90.f), FVector(0.10f, 0.10f, 0.08f), Steel, true, TEXT("M_Steel"));
		Rooms[Index].Opening = C + FVector(100.f, -220.f, 10.f);
		break;

	case 3: // locker room
		for (int32 i = 0; i < 6; ++i)
		{
			const float X = -250.f + i * 100.f;
			MakePart(Cube, C + FVector(X, -360.f, 100.f), FRotator::ZeroRotator, FVector(0.48f, 0.40f, 2.0f),
				FLinearColor(0.07f, 0.20f, 0.16f));
			MakePart(Cube, C + FVector(X, -340.f, 190.f), FRotator::ZeroRotator, FVector(0.24f, 0.02f, 0.35f), Dark, false);
		}
		MakePart(Cube, C + FVector(0.f, 150.f, 35.f), FRotator::ZeroRotator, FVector(3.2f, 0.45f, 0.12f), Wood, true, TEXT("M_Wood"));
		MakePart(Cylinder, C + FVector(-130.f, 150.f, 18.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.35f), Steel, true, TEXT("M_Steel"));
		MakePart(Cylinder, C + FVector(130.f, 150.f, 18.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.35f), Steel, true, TEXT("M_Steel"));
		Rooms[Index].Opening = C + FVector(0.f, -80.f, 0.f);
		break;

	case 4: // restaurant kitchen
		MakePart(Cube, C + FVector(0.f, -350.f, 30.f), FRotator::ZeroRotator, FVector(5.0f, 0.74f, 0.60f), Steel, true, TEXT("M_Steel"));
		MakePart(Cube, C + FVector(-250.f, -340.f, 50.f), FRotator::ZeroRotator, FVector(1.4f, 0.60f, 0.05f), Dark, false);
		for (int32 i = 0; i < 4; ++i)
		{
			MakePart(Cylinder, C + FVector(-300.f + (i % 2) * 100.f, -360.f + (i / 2) * 40.f, 100.f),
				FRotator::ZeroRotator, FVector(0.16f, 0.16f, 0.02f), FLinearColor(0.35f, 0.10f, 0.02f), false);
		}
		MakePart(Cylinder, C + FVector(-300.f, -350.f, 125.f), FRotator::ZeroRotator, FVector(0.28f, 0.28f, 0.22f), Steel, true, TEXT("M_Steel"));
		MakePart(Cylinder, C + FVector(100.f, -385.f, 125.f), FRotator::ZeroRotator, FVector(0.035f, 0.035f, 0.35f), Steel, true, TEXT("M_Steel"));
		for (int32 i = 0; i < 3; ++i)
		{
			MakePart(Cylinder, C + FVector(-180.f + i * 120.f, -395.f, 250.f), FRotator::ZeroRotator,
				FVector(0.18f, 0.18f, 0.10f), Steel, false, TEXT("M_Steel"));
		}
		Rooms[Index].Opening = SnakeFixtures::Sink(this, Root, C + FVector(100, -340, 94), Metal, Metal).EmergencePoint;
		bHollowFixture = true;
		break;

	case 5: // hotel bathroom
		Rooms[Index].Opening = SnakeFixtures::Bathtub(this, Root, C + FVector(0, -230, 0), Ceramic,
			FixtureMaterial(TEXT("M_Ceramic"), FLinearColor(.025f, .075f, .085f))).EmergencePoint;
		bHollowFixture = true;
		MakePart(Cylinder, C + FVector(0.f, -280.f, 52.f), FRotator::ZeroRotator, FVector(0.08f, 0.08f, 0.10f), Steel, true, TEXT("M_Steel"));
		MakePart(Cylinder, C + FVector(85.f, -285.f, 80.f), FRotator::ZeroRotator, FVector(0.04f, 0.04f, 0.28f), Steel, true, TEXT("M_Steel"));
		MakePart(Cylinder, C + FVector(85.f, -255.f, 96.f), FRotator(0.f, 0.f, 90.f), FVector(0.03f, 0.03f, 0.14f), Steel, true, TEXT("M_Steel"));
		MakePart(Sphere, C + FVector(85.f, -285.f, 108.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.05f), Steel, true, TEXT("M_Steel"));
		MakePart(Cube, C + FVector(-260.f, -400.f, 200.f), FRotator::ZeroRotator, FVector(1.3f, 0.04f, 0.9f), FLinearColor(0.55f, 0.62f, 0.62f), false);
		break;

	case 6: // hospital washroom
		MakePart(Cube, C + FVector(120.f, -355.f, 30.f), FRotator::ZeroRotator, FVector(2.2f, 0.55f, 0.60f), White, true, TEXT("M_Ceramic"));
		MakePart(Cylinder, C + FVector(120.f, -380.f, 115.f), FRotator::ZeroRotator, FVector(0.035f, 0.035f, 0.30f), Steel, true, TEXT("M_Steel"));
		MakePart(Cube, C + FVector(-220.f, -380.f, 190.f), FRotator::ZeroRotator, FVector(0.8f, 0.04f, 0.7f), FLinearColor(0.65f, 0.72f, 0.72f), false);
		MakePart(Cylinder, C + FVector(-220.f, -300.f, 40.f), FRotator::ZeroRotator, FVector(0.30f, 0.30f, 0.36f), White, true, TEXT("M_Ceramic"));
		Rooms[Index].Opening = SnakeFixtures::Sink(this, Root, C + FVector(120, -340, 92), Ceramic, Metal).EmergencePoint;
		bHollowFixture = true;
		break;

	case 7: // office break room
		MakePart(Cube, C + FVector(-120.f, -355.f, 30.f), FRotator::ZeroRotator, FVector(2.6f, 0.55f, 0.60f), FLinearColor(0.22f, 0.18f, 0.13f), true, TEXT("M_Wood"));
		MakePart(Cylinder, C + FVector(-120.f, -380.f, 115.f), FRotator::ZeroRotator, FVector(0.035f, 0.035f, 0.30f), Steel, true, TEXT("M_Steel"));
		MakePart(Cube, C + FVector(-300.f, -380.f, 160.f), FRotator::ZeroRotator, FVector(0.5f, 0.35f, 0.6f), FLinearColor(0.06f, 0.06f, 0.06f));
		MakePart(Cube, C + FVector(120.f, 120.f, 75.f), FRotator::ZeroRotator, FVector(1.6f, 0.9f, 0.06f), Wood, true, TEXT("M_Wood"));
		MakePart(Cylinder, C + FVector(120.f, 120.f, 36.f), FRotator::ZeroRotator, FVector(0.06f, 0.06f, 0.72f), Steel, true, TEXT("M_Steel"));
		MakePart(Cube, C + FVector(120.f, -20.f, 42.f), FRotator::ZeroRotator, FVector(0.45f, 0.45f, 0.08f), FLinearColor(0.12f, 0.12f, 0.14f));
		MakePart(Cube, C + FVector(120.f, 260.f, 42.f), FRotator::ZeroRotator, FVector(0.45f, 0.45f, 0.08f), FLinearColor(0.12f, 0.12f, 0.14f));
		Rooms[Index].Opening = SnakeFixtures::Sink(this, Root, C + FVector(-120, -340, 92), Ceramic, Metal).EmergencePoint;
		bHollowFixture = true;
		break;

	case 8: // morgue
		MakePart(Cube, C + FVector(-150.f, -150.f, 50.f), FRotator::ZeroRotator, FVector(2.0f, 0.75f, 0.95f), Steel, true, TEXT("M_Steel"));
		MakePart(Cube, C + FVector(160.f, -150.f, 50.f), FRotator::ZeroRotator, FVector(2.0f, 0.75f, 0.95f), Steel, true, TEXT("M_Steel"));
		MakePart(Cube, C + FVector(-150.f, -150.f, 102.f), FRotator::ZeroRotator, FVector(1.9f, 0.68f, 0.02f), White, true, TEXT("M_Ceramic"));
		MakePart(Cube, C + FVector(-150.f, -150.f, 108.f), FRotator::ZeroRotator, FVector(1.55f, 0.5f, 0.08f), White, false);
		MakePart(Sphere, C + FVector(-205.f, -150.f, 118.f), FRotator::ZeroRotator, FVector(0.13f, 0.13f, 0.10f), White, false);
		MakePart(Cube, C + FVector(-360.f, -400.f, 180.f), FRotator::ZeroRotator, FVector(1.2f, 0.05f, 0.7f), FLinearColor(0.35f, 0.40f, 0.40f), false);
		for (int32 i = 0; i < 4; ++i)
		{
			MakePart(Cylinder, C + FVector(60.f + i * 40.f, -380.f, 200.f), FRotator::ZeroRotator,
				FVector(0.06f, 0.06f, 0.22f), FLinearColor(0.30f, 0.45f, 0.40f), false);
		}
		Rooms[Index].Opening = C + FVector(0.f, -120.f, 0.f);
		break;

	default:
		break;
	}

	// Floor-drain marker is flush with its support surface, not a floating cap.
	// Raised fixtures have actual open bores and need no dark overlay.
	if (Sphere && !bHollowFixture)
	{
		MakePart(Sphere, Rooms[Index].Opening + FVector(0, 0, .04f), FRotator::ZeroRotator,
			FVector(0.18f, 0.18f, 0.0008f), Dark, false);
	}
}

void ASnakeWorld::DressRoom(int32 Type, const FVector& C, const FLinearColor& Accent, const FLinearColor& Wall)
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	const FLinearColor Steel(0.30f, 0.31f, 0.33f);
	const FLinearColor White(0.72f, 0.72f, 0.68f);
	const FLinearColor Dark(0.015f, 0.018f, 0.016f);
	const FLinearColor Wood(0.16f, 0.10f, 0.055f);
	const FLinearColor Glass(0.20f, 0.30f, 0.34f);
	const FLinearColor Wet(0.01f, 0.05f, 0.06f);

	// Tiled band around the fixture wall and a ceiling panel, in every room.
	for (int32 i = 0; i < 5; ++i)
	{
		MakePart(Cube, C + FVector(0.f, -404.f, 30.f + i * 55.f), FRotator::ZeroRotator,
			FVector(7.9f, 0.02f, 0.035f), Wall * 1.25f, false);
	}
	MakePart(Cube, C + FVector(0.f, 0.f, 306.f), FRotator::ZeroRotator, FVector(1.6f, 0.5f, 0.04f),
		FLinearColor(0.08f, 0.08f, 0.075f), false);

	// A wet patch near the fixture.
	MakePart(Sphere, C + FVector(60.f, -240.f, 2.f), FRotator::ZeroRotator, FVector(0.55f, 0.38f, 0.012f), Wet, false);

	// Floor grout lines and grime, so the surface does not read as a flat plane.
	const FLinearColor Grout(0.060f, 0.060f, 0.050f);
	for (int32 i = -8; i <= 8; ++i)
	{
		MakePart(Cube, C + FVector(i * 50.f, 0.f, 0.015f), FRotator::ZeroRotator, FVector(0.003f, 8.f, 0.0001f), Grout, false);
		MakePart(Cube, C + FVector(0.f, i * 50.f, 0.015f), FRotator::ZeroRotator, FVector(8.f, 0.003f, 0.0001f), Grout, false);
	}
	MakePart(Sphere, C + FVector(-310.f, -403.f, 48.f), FRotator::ZeroRotator, FVector(0.75f, 0.03f, 0.35f), FLinearColor(0.018f, 0.016f, 0.013f), false);
	MakePart(Sphere, C + FVector(300.f, -403.f, 30.f), FRotator::ZeroRotator, FVector(0.55f, 0.03f, 0.28f), FLinearColor(0.02f, 0.018f, 0.015f), false);
	MakePart(Sphere, C + FVector(-250.f, 220.f, 1.8f), FRotator::ZeroRotator, FVector(0.85f, 0.45f, 0.012f), FLinearColor(0.018f, 0.018f, 0.016f), false);

	// A bin, in most rooms.
	if (Type != 2)
	{
		MakePart(Cylinder, C + FVector(300.f, -320.f, 32.f), FRotator::ZeroRotator, FVector(0.19f, 0.19f, 0.64f), Steel, true, TEXT("M_Steel"));
	}

	switch (Type)
	{
	case 0: // toilet: mirror, towel, paper, shelf
		MakePart(Cube, C + FVector(0.f, -402.f, 165.f), FRotator::ZeroRotator, FVector(1.2f, 0.04f, 1.0f), Dark, false);
		MakePart(Cube, C + FVector(0.f, -399.f, 165.f), FRotator::ZeroRotator, FVector(1.05f, 0.02f, 0.86f), Glass, false);
		MakePart(Cylinder, C + FVector(-160.f, -392.f, 170.f), FRotator(90.f, 0.f, 0.f), FVector(0.035f, 0.035f, 0.75f), Steel, true, TEXT("M_Steel"));
		MakePart(Cube, C + FVector(-160.f, -390.f, 125.f), FRotator::ZeroRotator, FVector(0.75f, 0.10f, 0.75f), White, false);
		MakePart(Cylinder, C + FVector(70.f, -325.f, 82.f), FRotator(90.f, 0.f, 0.f), FVector(0.09f, 0.09f, 0.12f), White, true, TEXT("M_Ceramic"));
		MakePart(Cube, C + FVector(0.f, -180.f, 0.05f), FRotator::ZeroRotator, FVector(1.7f, 1.0f, 0.001f), FLinearColor(0.18f, 0.12f, 0.10f), false, TEXT("M_Cloth"));
		MakePart(Cube, C + FVector(-330.f, -402.f, 230.f), FRotator::ZeroRotator, FVector(0.8f, 0.05f, 0.55f), Dark, false);
		break;

	case 1: // kitchen: fridge, window, table, rug
		MakePart(Cube, C + FVector(300.f, -330.f, 90.f), FRotator::ZeroRotator, FVector(0.85f, 0.75f, 1.80f), FLinearColor(0.62f, 0.64f, 0.60f));
		MakePart(Cube, C + FVector(300.f, -368.f, 100.f), FRotator::ZeroRotator, FVector(0.02f, 0.04f, 0.10f), Dark, false);
		MakePart(Cube, C + FVector(-300.f, -403.f, 210.f), FRotator::ZeroRotator, FVector(1.7f, 0.04f, 1.2f), FLinearColor(0.05f, 0.10f, 0.16f), false);
		MakePart(Cube, C + FVector(-300.f, -399.f, 270.f), FRotator::ZeroRotator, FVector(1.9f, 0.05f, 0.08f), Wood, false, TEXT("M_Wood"));
		MakePart(Cube, C + FVector(0.f, 180.f, 78.f), FRotator::ZeroRotator, FVector(1.8f, 1.0f, 0.08f), Wood, true, TEXT("M_Wood"));
		MakePart(Cylinder, C + FVector(-60.f, 120.f, 38.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.76f), Steel, true, TEXT("M_Steel"));
		MakePart(Cylinder, C + FVector(60.f, 120.f, 38.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.76f), Steel, true, TEXT("M_Steel"));
		MakePart(Cube, C + FVector(-60.f, 260.f, 48.f), FRotator::ZeroRotator, FVector(0.5f, 0.5f, 0.06f), Wood, true, TEXT("M_Wood"));
		MakePart(Cube, C + FVector(60.f, 260.f, 48.f), FRotator::ZeroRotator, FVector(0.5f, 0.5f, 0.06f), Wood, true, TEXT("M_Wood"));
		MakePart(Cube, C + FVector(0.f, 155.f, 0.05f), FRotator::ZeroRotator, FVector(2.2f, 1.4f, 0.001f), FLinearColor(0.22f, 0.08f, 0.06f), false, TEXT("M_Cloth"));
		break;

	case 2: // shower: glass panel, bottles, bench, mat
		MakePart(Cube, C + FVector(300.f, -210.f, 120.f), FRotator::ZeroRotator, FVector(0.03f, 2.0f, 2.2f), Glass, false);
		MakePart(Cube, C + FVector(300.f, -110.f, 120.f), FRotator::ZeroRotator, FVector(0.06f, 0.06f, 2.2f), Steel, false, TEXT("M_Steel"));
		MakePart(Cube, C + FVector(180.f, -340.f, 150.f), FRotator::ZeroRotator, FVector(1.2f, 0.18f, 0.05f), White, false);
		for (int32 i = 0; i < 3; ++i)
		{
			MakePart(Cylinder, C + FVector(130.f + i * 45.f, -340.f, 165.f), FRotator::ZeroRotator,
				FVector(0.06f, 0.06f, 0.20f), FLinearColor(0.15f + i * 0.2f, 0.35f, 0.25f), false);
		}
		MakePart(Cube, C + FVector(180.f, -180.f, 10.05f), FRotator::ZeroRotator, FVector(1.6f, 1.0f, 0.001f),
			FLinearColor(0.20f, 0.22f, 0.24f), false);
		MakePart(Cube, C + FVector(50.f, -330.f, 35.f), FRotator::ZeroRotator, FVector(0.9f, 0.35f, 0.08f), Wood, true, TEXT("M_Wood"));
		break;

	case 3: // locker room: posters, towels, second bench
		MakePart(Cube, C + FVector(-250.f, -403.f, 210.f), FRotator::ZeroRotator, FVector(1.1f, 0.04f, 0.75f), FLinearColor(0.35f, 0.30f, 0.12f), false);
		MakeSign(TEXT("GO TEAM"), C + FVector(-250.f, -398.f, 206.f), FRotator(0.f, 180.f, 0.f), 20.f, FColor(240, 210, 80));
		MakePart(Cube, C + FVector(180.f, 180.f, 35.f), FRotator::ZeroRotator, FVector(2.6f, 0.45f, 0.12f), Wood, true, TEXT("M_Wood"));
		MakePart(Cylinder, C + FVector(80.f, 180.f, 18.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.35f), Steel, true, TEXT("M_Steel"));
		MakePart(Cylinder, C + FVector(280.f, 180.f, 18.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.35f), Steel, true, TEXT("M_Steel"));
		for (int32 i = 0; i < 3; ++i)
		{
			MakePart(Cube, C + FVector(-60.f + i * 70.f, 160.f, 44.f), FRotator::ZeroRotator,
				FVector(0.35f, 0.25f, 0.06f), White, false);
		}
		MakePart(Cube, C + FVector(300.f, 300.f, 3.f), FRotator::ZeroRotator, FVector(1.0f, 0.7f, 0.02f),
			FLinearColor(0.15f, 0.18f, 0.20f), false);
		break;

	case 4: // restaurant: hood, prep table, plates, knife block
		MakePart(Cube, C + FVector(-250.f, -350.f, 260.f), FRotator::ZeroRotator, FVector(2.2f, 0.9f, 0.55f), Steel, true, TEXT("M_Steel"));
		MakePart(Cube, C + FVector(150.f, 110.f, 76.f), FRotator::ZeroRotator, FVector(2.0f, 0.9f, 0.08f), Steel, true, TEXT("M_Steel"));
		MakePart(Cylinder, C + FVector(60.f, 110.f, 38.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.76f), Steel, true, TEXT("M_Steel"));
		MakePart(Cylinder, C + FVector(240.f, 110.f, 38.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.76f), Steel, true, TEXT("M_Steel"));
		for (int32 i = 0; i < 4; ++i)
		{
			MakePart(Cylinder, C + FVector(200.f, -300.f, 30.f + i * 5.f), FRotator::ZeroRotator,
				FVector(0.22f, 0.22f, 0.03f), White, false);
		}
		MakePart(Cube, C + FVector(300.f, -300.f, 110.f), FRotator::ZeroRotator, FVector(0.15f, 0.30f, 0.25f), Dark);
		MakeSign(TEXT("SERVICE"), C + FVector(0.f, -398.f, 250.f), FRotator(0.f, 180.f, 0.f), 24.f, FColor(240, 90, 60));
		break;

	case 5: // hotel: vanity, mirror, candles, bath mat, bottle
		MakePart(Cube, C + FVector(-260.f, -355.f, 45.f), FRotator::ZeroRotator, FVector(1.4f, 0.55f, 0.90f), White, true, TEXT("M_Ceramic"));
		MakePart(Cube, C + FVector(-260.f, -399.f, 170.f), FRotator::ZeroRotator, FVector(1.1f, 0.04f, 0.9f), Dark, false);
		MakePart(Cube, C + FVector(-260.f, -396.f, 170.f), FRotator::ZeroRotator, FVector(0.95f, 0.02f, 0.8f), Glass, false);
		MakePart(Cylinder, C + FVector(60.f, -395.f, 185.f), FRotator(90.f, 0.f, 0.f), FVector(0.035f, 0.035f, 0.8f), FLinearColor(0.75f, 0.65f, 0.35f));
		MakePart(Cube, C + FVector(20.f, -399.f, 185.f), FRotator::ZeroRotator, FVector(0.05f, 0.12f, 0.05f), Steel, true, TEXT("M_Steel"));
		MakePart(Cube, C + FVector(100.f, -399.f, 185.f), FRotator::ZeroRotator, FVector(0.05f, 0.12f, 0.05f), Steel, true, TEXT("M_Steel"));
		for (int32 i = 0; i < 3; ++i)
		{
			MakePart(Cylinder, C + FVector(200.f + i * 30.f, -380.f, 70.f), FRotator::ZeroRotator,
				FVector(0.05f, 0.05f, 0.24f), White, false);
		}
		MakePart(Cylinder, C + FVector(250.f, -380.f, 50.f), FRotator::ZeroRotator, FVector(0.06f, 0.06f, 0.5f), FLinearColor(0.10f, 0.18f, 0.08f), false);
		MakePart(Cube, C + FVector(0.f, -160.f, 0.05f), FRotator::ZeroRotator, FVector(1.8f, 1.1f, 0.001f), FLinearColor(0.45f, 0.42f, 0.35f), false, TEXT("M_Cloth"));
		MakePart(Cube, C + FVector(-300.f, -400.f, 220.f), FRotator::ZeroRotator, FVector(1.6f, 0.05f, 1.1f), FLinearColor(0.05f, 0.08f, 0.12f), false);
		break;

	case 6: // hospital: cabinet, grab bar, dispenser, sign
		MakePart(Cube, C + FVector(180.f, -401.f, 190.f), FRotator::ZeroRotator, FVector(0.8f, 0.05f, 0.80f), White, false);
		MakePart(Cylinder, C + FVector(-60.f, -395.f, 170.f), FRotator(90.f, 0.f, 0.f), FVector(0.03f, 0.03f, 0.9f), Steel, true, TEXT("M_Steel"));
		MakePart(Cube, C + FVector(300.f, -398.f, 150.f), FRotator::ZeroRotator, FVector(0.4f, 0.06f, 0.5f), White, false);
		MakeSign(TEXT("WASH HANDS"), C + FVector(-250.f, -398.f, 230.f), FRotator(0.f, 180.f, 0.f), 18.f, FColor(120, 220, 250));
		MakePart(Cylinder, C + FVector(260.f, 260.f, 40.f), FRotator::ZeroRotator, FVector(0.30f, 0.30f, 0.36f), White, true, TEXT("M_Ceramic"));
		MakePart(Cube, C + FVector(260.f, 200.f, 70.f), FRotator::ZeroRotator, FVector(0.55f, 0.55f, 0.06f), FLinearColor(0.10f, 0.10f, 0.12f));
		break;

	case 8: // morgue: cabinets, jars, clipboard, sheet
		MakePart(Cube, C + FVector(300.f, -399.f, 180.f), FRotator::ZeroRotator, FVector(1.0f, 0.05f, 0.8f), White, false);
		MakePart(Cube, C + FVector(300.f, -396.f, 180.f), FRotator::ZeroRotator, FVector(0.85f, 0.02f, 0.65f), Glass, false);
		MakePart(Cube, C + FVector(-380.f, -398.f, 210.f), FRotator::ZeroRotator, FVector(0.4f, 0.03f, 0.55f), FLinearColor(0.55f, 0.45f, 0.20f), false);
		break;

	case 7: // office: fridge, board, cooler, window
		MakePart(Cube, C + FVector(300.f, -330.f, 90.f), FRotator::ZeroRotator, FVector(0.8f, 0.7f, 1.8f), FLinearColor(0.55f, 0.56f, 0.52f));
		MakePart(Cube, C + FVector(-280.f, -401.f, 200.f), FRotator::ZeroRotator, FVector(1.3f, 0.05f, 0.9f), FLinearColor(0.30f, 0.25f, 0.15f), false);
		for (int32 i = 0; i < 4; ++i)
		{
			MakePart(Cube, C + FVector(-330.f + (i % 2) * 90.f, -397.f, 220.f - (i / 2) * 55.f), FRotator::ZeroRotator,
				FVector(0.30f, 0.01f, 0.32f), White, false);
		}
		MakePart(Cylinder, C + FVector(-310.f, -390.f, 55.f), FRotator::ZeroRotator, FVector(0.18f, 0.18f, 0.9f), Steel, true, TEXT("M_Steel"));
		MakePart(Sphere, C + FVector(-310.f, -390.f, 115.f), FRotator::ZeroRotator, FVector(0.18f, 0.18f, 0.22f), FLinearColor(0.25f, 0.55f, 0.80f), false);
		MakePart(Cube, C + FVector(250.f, -400.f, 210.f), FRotator::ZeroRotator, FVector(1.4f, 0.04f, 1.0f), FLinearColor(0.05f, 0.08f, 0.12f), false);
		break;

	default:
		break;
	}
}
