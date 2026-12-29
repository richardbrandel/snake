#include "SnakeWorld.h"

#include "Components/LightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SnakePawn.h"
#include "Victim.h"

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
	const FVector& Scale, const FLinearColor& Color, bool bCollision)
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
	RoomCapture->FOVAngle = 72.f;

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
	int32 TotalVictims = 0;
	for (const FRoomRuntime& R : Rooms)
	{
		if (!R.Opening.IsNearlyZero()) ++ValidOpenings;
		TotalVictims += R.Victims.Num();
	}
	UE_LOG(LogTemp, Warning, TEXT("SNAKE INVARIANT rooms=%d openings=%d tunnels=%d victims=%d"),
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

	if (CurrentRoom == -1)
	{
		if (FVector::Dist2D(Loc, GrateLocation) < 135.f)
		{
			EnterSewer();
		}
	}
	else if (CurrentRoom == -2 && TransitionCooldown <= 0.f)
	{
		for (int32 i = 0; i < TunnelPoints.Num(); ++i)
		{
			if (FVector::Dist2D(Loc, TunnelPoints[i]) < 115.f)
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
		return TEXT("ALL EIGHT ROOMS ARE YOURS.");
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
		Snake->ShowMessage(TEXT("The sewer. Eight tunnels. Eight signs. Choose."), 4.f);
	}
}

void ASnakeWorld::EnterRoom(int32 Index)
{
	if (!Rooms.IsValidIndex(Index) || !Snake)
	{
		return;
	}

	CurrentRoom = Index;
	TransitionCooldown = 3.f;

	const FRoomRuntime& R = Rooms[Index];
	const FVector Start = R.Opening - FVector(0.f, 0.f, 80.f);
	const FVector End = R.Opening + FVector(0.f, 0.f, 10.f);

	Snake->BeginEmergence(Start, End);
	Snake->SetActorRotation(FRotator(0.f, 90.f, 0.f));
	if (AController* C = Snake->GetController())
	{
		C->SetControlRotation(FRotator(-14.f, 90.f, 0.f));
	}
	Snake->ShowMessage(FString::Printf(TEXT("%s.  Something is in here with you."), *R.Title), 4.f);

	for (AVictim* V : Rooms[Index].Victims)
	{
		if (V) V->Panic();
	}

	if (RoomCapture)
	{
		RoomCapture->SetWorldLocation(R.CamLoc);
		RoomCapture->SetWorldRotation(R.CamRot);
		RoomCapture->bCaptureEveryFrame = true;
	}
}

bool ASnakeWorld::RequestSlipAway()
{
	if (CurrentRoom < 0 || !Snake || !Rooms.IsValidIndex(CurrentRoom))
	{
		return false;
	}

	if (FVector::Dist2D(Snake->GetActorLocation(), Rooms[CurrentRoom].Opening) > 230.f)
	{
		Snake->ShowMessage(TEXT("Get back to the opening.  E does nothing in the middle of the room."), 2.5f);
		return false;
	}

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

bool ASnakeWorld::TryBite(const FVector& HeadLocation, const FVector& Forward, FString& OutLine)
{
	if (CurrentRoom < 0 || !Rooms.IsValidIndex(CurrentRoom))
	{
		return false;
	}

	AVictim* Best = nullptr;
	float BestDist = 245.f;

	for (AVictim* V : Rooms[CurrentRoom].Victims)
	{
		if (!V || V->IsBitten())
		{
			continue;
		}
		const FVector To = V->GetActorLocation() - HeadLocation;
		const float D = To.Size();
		if (D > BestDist)
		{
			continue;
		}
		if (FVector::DotProduct(Forward, To.GetSafeNormal()) < -0.35f)
		{
			continue;
		}
		Best = V;
		BestDist = D;
	}

	if (!Best)
	{
		return false;
	}

	Best->GetBitten();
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
	V->FinishSpawning(Transform);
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
	const FLinearColor Wall(0.055f, 0.075f, 0.065f);
	const FLinearColor Floor(0.035f, 0.050f, 0.045f);
	const FLinearColor Water(0.010f, 0.045f, 0.035f);
	const FLinearColor Pipe(0.10f, 0.10f, 0.09f);
	const FLinearColor Glow(0.20f, 0.85f, 0.45f);

	MakePart(Cube, Hub + FVector(0.f, 0.f, -12.f), FRotator::ZeroRotator, FVector(34.f, 10.f, 0.24f), Floor);
	MakePart(Cube, Hub + FVector(0.f, 0.f, 375.f), FRotator::ZeroRotator, FVector(34.f, 10.f, 0.3f), Wall);
	MakePart(Cube, Hub + FVector(0.f, -500.f, 180.f), FRotator::ZeroRotator, FVector(34.f, 0.4f, 3.6f), Wall);
	MakePart(Cube, Hub + FVector(0.f, 500.f, 180.f), FRotator::ZeroRotator, FVector(34.f, 0.4f, 3.6f), Wall);
	MakePart(Cube, Hub + FVector(-1700.f, 0.f, 180.f), FRotator::ZeroRotator, FVector(0.4f, 10.f, 3.6f), Wall);
	MakePart(Cube, Hub + FVector(1700.f, 0.f, 180.f), FRotator::ZeroRotator, FVector(0.4f, 10.f, 3.6f), Wall);

	// The wet channel down the middle.
	MakePart(Cube, Hub + FVector(0.f, 0.f, 2.f), FRotator::ZeroRotator, FVector(33.f, 2.6f, 0.1f), Water, false);

	// Long pipes along both walls.
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		MakePart(Cylinder, Hub + FVector(0.f, Side * 440.f, 300.f), FRotator(90.f, 0.f, 0.f),
			FVector(0.28f, 0.28f, 33.f), Pipe, false);
		MakePart(Cylinder, Hub + FVector(0.f, Side * 440.f, 210.f), FRotator(90.f, 0.f, 0.f),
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

	for (const FMouth& M : Mouths)
	{
		const bool bEnd = (M.Side == 0.f);
		const FVector MouthLoc = bEnd ? FVector(M.X, 0.f, 120.f) : FVector(M.X, M.Side * 485.f, 120.f);
		MakePart(Cube, MouthLoc, FRotator::ZeroRotator,
			bEnd ? FVector(0.18f, 2.2f, 2.5f) : FVector(2.2f, 0.18f, 2.5f),
			FLinearColor(0.004f, 0.006f, 0.005f), false);

		// A green rim around the hole, so the eye reads "tunnel".
		MakePart(Cube, MouthLoc + FVector(0.f, 0.f, 128.f), FRotator::ZeroRotator,
			bEnd ? FVector(0.10f, 2.4f, 0.10f) : FVector(2.4f, 0.10f, 0.10f), Glow, false);
		MakePart(Cube, MouthLoc - FVector(0.f, 0.f, 128.f), FRotator::ZeroRotator,
			bEnd ? FVector(0.10f, 2.4f, 0.10f) : FVector(2.4f, 0.10f, 0.10f), Glow, false);

		const FRotator SignRot(0.f, bEnd ? 180.f : (M.Side > 0.f ? -90.f : 90.f), 0.f);
		MakeSign(ShortNames[M.Room],
			bEnd ? FVector(M.X - 30.f, 0.f, 240.f) : FVector(M.X, M.Side * 455.f, 205.f),
			SignRot, 26.f, FColor(120, 230, 130));

		TunnelPoints.Add(bEnd ? FVector(M.X - 100.f, 0.f, 8.f) : FVector(M.X, M.Side * 330.f, 8.f));
		TunnelRooms.Add(M.Room);

		APointLight* PL = GetWorld()->SpawnActor<APointLight>(APointLight::StaticClass(),
			bEnd ? FVector(M.X - 60.f, 0.f, 150.f) : FVector(M.X, M.Side * 420.f, 150.f), FRotator::ZeroRotator);
		if (PL)
		{
			PL->SetMobility(EComponentMobility::Movable);
			PL->GetLightComponent()->SetIntensity(3500.f);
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
			PL->GetLightComponent()->SetIntensity(4200.f);
			PL->GetLightComponent()->SetLightColor(FLinearColor(0.30f, 0.65f, 0.55f));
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

	BuildRoom(1, 1, TEXT("kitchen"), TEXT("THE KITCHEN"), TEXT("nose"),
		TEXT("You come up the sink and bite Maya's nose."),
		FLinearColor(0.20f, 0.13f, 0.08f), FLinearColor(0.42f, 0.36f, 0.26f), FLinearColor(1.00f, 0.68f, 0.30f));

	BuildRoom(2, 2, TEXT("shower"), TEXT("THE SHOWER"), TEXT("calf"),
		TEXT("You bite a soapy calf. The scream is enormous."),
		FLinearColor(0.10f, 0.18f, 0.24f), FLinearColor(0.22f, 0.38f, 0.46f), FLinearColor(0.35f, 0.75f, 1.00f));

	BuildRoom(3, 3, TEXT("locker"), TEXT("THE SCHOOL LOCKER ROOM"), TEXT("ankle"),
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
	MakePart(Cube, C + FVector(0.f, 0.f, -10.f), FRotator::ZeroRotator, FVector(8.2f, 8.2f, 0.2f), FloorColor);
	MakePart(Cube, C + FVector(0.f, 0.f, 330.f), FRotator::ZeroRotator, FVector(8.2f, 8.2f, 0.2f), WallColor);
	MakePart(Cube, C + FVector(-410.f, 0.f, 160.f), FRotator::ZeroRotator, FVector(0.2f, 8.2f, 3.3f), WallColor);
	MakePart(Cube, C + FVector(410.f, 0.f, 160.f), FRotator::ZeroRotator, FVector(0.2f, 8.2f, 3.3f), WallColor);
	MakePart(Cube, C + FVector(0.f, -410.f, 160.f), FRotator::ZeroRotator, FVector(8.2f, 0.2f, 3.3f), WallColor);
	MakePart(Cube, C + FVector(0.f, 410.f, 160.f), FRotator::ZeroRotator, FVector(8.2f, 0.2f, 3.3f), WallColor);

	// Door.
	MakePart(Cube, C + FVector(408.f, -190.f, 108.f), FRotator::ZeroRotator, FVector(0.08f, 0.90f, 2.10f),
		FLinearColor(0.10f, 0.06f, 0.035f));
	MakePart(Cube, C + FVector(403.f, -190.f, 108.f), FRotator::ZeroRotator, FVector(0.03f, 0.055f, 0.055f),
		FLinearColor(0.60f, 0.55f, 0.30f), false);

	// Accent strip and a couple of tiles for scale.
	MakePart(Cube, C + FVector(0.f, -404.f, 40.f), FRotator::ZeroRotator, FVector(8.0f, 0.03f, 0.12f), AccentColor, false);

	BuildFixture(Type, C, AccentColor, WallColor);
	DressRoom(Type, C, AccentColor, WallColor);

	// Room camera: corner opposite the fixture wall, looking at the action.
	Rooms[Index].CamLoc = C + FVector(-150.f, 30.f, 150.f);
	Rooms[Index].CamRot = (C + FVector(0.f, -230.f, 85.f) - Rooms[Index].CamLoc).Rotation();

	// Light.
	APointLight* L = GetWorld()->SpawnActor<APointLight>(APointLight::StaticClass(),
		C + FVector(0.f, -40.f, 200.f), FRotator::ZeroRotator);
	if (L)
	{
		L->SetMobility(EComponentMobility::Movable);
		L->GetLightComponent()->SetIntensity(8000.f);
		L->GetLightComponent()->SetLightColor(AccentColor * 0.8f + FLinearColor(0.25f, 0.25f, 0.25f));
		if (UPointLightComponent* PLC = Cast<UPointLightComponent>(L->GetLightComponent()))
		{
			PLC->SetAttenuationRadius(1300.f);
		}
	}

	APointLight* Fill = GetWorld()->SpawnActor<APointLight>(APointLight::StaticClass(),
		C + FVector(0.f, 250.f, 220.f), FRotator::ZeroRotator);
	if (Fill)
	{
		Fill->SetMobility(EComponentMobility::Movable);
		Fill->GetLightComponent()->SetIntensity(3000.f);
		Fill->GetLightComponent()->SetLightColor(FLinearColor(0.65f, 0.70f, 0.80f));
		if (UPointLightComponent* FLC = Cast<UPointLightComponent>(Fill->GetLightComponent()))
		{
			FLC->SetAttenuationRadius(1000.f);
		}
	}

	// Victims.
	const FLinearColor ShirtA(0.18f, 0.28f, 0.45f);
	const FLinearColor ShirtB(0.45f, 0.18f, 0.22f);
	const FLinearColor ShirtC(0.25f, 0.42f, 0.25f);
	const FLinearColor SkinShirt(0.55f, 0.38f, 0.30f);

	switch (Type)
	{
	case 0:
		SpawnVictim(Index, C + FVector(0.f, -120.f, 88.f), 90.f, TEXT("a man"), BitePart, BiteLine, false, ShirtA);
		break;
	case 1:
		// 2026-12-29: Maya, the first Character Library MetaHuman, replaces the kitchen woman.
		SpawnVictim(Index, C + FVector(0.f, -190.f, 88.f), -90.f, TEXT("Maya"), BitePart, BiteLine, true, ShirtB);
		break;
	case 2:
		SpawnVictim(Index, C + FVector(100.f, -140.f, 88.f), -90.f, TEXT("a woman"), BitePart, BiteLine, true, SkinShirt);
		break;
	case 3:
		SpawnVictim(Index, C + FVector(-210.f, -120.f, 88.f), 90.f, TEXT("a schoolboy"), BitePart, BiteLine, false, ShirtA);
		SpawnVictim(Index, C + FVector(150.f, -90.f, 88.f), -90.f, TEXT("a schoolgirl"), BitePart, BiteLine, true, ShirtB);
		SpawnVictim(Index, C + FVector(220.f, 170.f, 88.f), 180.f, TEXT("a schoolboy"), BitePart, BiteLine, false, ShirtC);
		SpawnVictim(Index, C + FVector(-150.f, 190.f, 88.f), 0.f, TEXT("a schoolgirl"), BitePart, BiteLine, true, ShirtA);
		break;
	case 4:
		SpawnVictim(Index, C + FVector(100.f, -190.f, 88.f), -90.f, TEXT("a chef"), BitePart, BiteLine, false, FLinearColor(0.70f, 0.70f, 0.68f));
		SpawnVictim(Index, C + FVector(-220.f, 140.f, 88.f), 0.f, TEXT("a line cook"), BitePart, BiteLine, false, ShirtB);
		break;
	case 5:
		SpawnVictim(Index, C + FVector(0.f, -200.f, 148.f), -90.f, TEXT("a hotel guest"), BitePart, BiteLine, true, FLinearColor(0.60f, 0.55f, 0.48f));
		break;
	case 6:
		SpawnVictim(Index, C + FVector(120.f, -190.f, 88.f), -90.f, TEXT("a nurse"), BitePart, BiteLine, true, FLinearColor(0.72f, 0.78f, 0.80f));
		break;
	case 7:
		SpawnVictim(Index, C + FVector(-120.f, -185.f, 88.f), -90.f, TEXT("an intern"), BitePart, BiteLine, false, ShirtC);
		SpawnVictim(Index, C + FVector(170.f, 160.f, 88.f), 180.f, TEXT("a manager"), BitePart, BiteLine, true, ShirtB);
		break;
	case 8:
		SpawnVictim(Index, C + FVector(40.f, 10.f, 88.f), -90.f, TEXT("a mortician"), BitePart, BiteLine, true, FLinearColor(0.55f, 0.62f, 0.60f));
		break;
	default:
		break;
	}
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

	switch (Type)
	{
	case 0: // toilet
		MakePart(Cube, C + FVector(0.f, -380.f, 205.f), FRotator::ZeroRotator, FVector(0.55f, 0.24f, 0.70f), White);
		MakePart(Cylinder, C + FVector(0.f, -270.f, 35.f), FRotator::ZeroRotator, FVector(0.30f, 0.30f, 0.36f), White);
		MakePart(Cylinder, C + FVector(0.f, -270.f, 58.f), FRotator::ZeroRotator, FVector(0.34f, 0.34f, 0.05f), White);
		MakePart(Sphere, C + FVector(0.f, -270.f, 58.f), FRotator::ZeroRotator, FVector(0.16f, 0.13f, 0.04f), Dark);
		Rooms[Index].Opening = C + FVector(0.f, -270.f, 58.f);
		break;

	case 1: // kitchen sink
		MakePart(Cube, C + FVector(0.f, -355.f, 45.f), FRotator::ZeroRotator, FVector(3.4f, 0.60f, 0.90f), Wood);
		MakePart(Cube, C + FVector(0.f, -340.f, 92.f), FRotator::ZeroRotator, FVector(1.15f, 0.42f, 0.10f), Dark);
		MakePart(Cylinder, C + FVector(0.f, -385.f, 120.f), FRotator::ZeroRotator, FVector(0.035f, 0.035f, 0.35f), Steel);
		MakePart(Cylinder, C + FVector(0.f, -355.f, 145.f), FRotator(0.f, 0.f, 90.f), FVector(0.030f, 0.030f, 0.16f), Steel);
		MakePart(Cube, C + FVector(0.f, -395.f, 220.f), FRotator::ZeroRotator, FVector(3.0f, 0.28f, 1.0f), Wood);
		MakePart(Cube, C + FVector(0.f, -390.f, 275.f), FRotator::ZeroRotator, FVector(3.0f, 0.22f, 0.5f), Wood);
		Rooms[Index].Opening = C + FVector(0.f, -340.f, 98.f);
		break;

	case 2: // shower
		MakePart(Cube, C + FVector(180.f, -220.f, 5.f), FRotator::ZeroRotator, FVector(2.4f, 2.4f, 0.1f), FLinearColor(0.30f, 0.42f, 0.48f));
		MakePart(Cube, C + FVector(300.f, -220.f, 120.f), FRotator::ZeroRotator, FVector(0.08f, 2.4f, 2.4f), FLinearColor(0.22f, 0.40f, 0.48f));
		MakePart(Cube, C + FVector(180.f, -340.f, 120.f), FRotator::ZeroRotator, FVector(2.4f, 0.08f, 2.4f), FLinearColor(0.22f, 0.40f, 0.48f));
		MakePart(Cylinder, C + FVector(180.f, -330.f, 235.f), FRotator(0.f, 0.f, 0.f), FVector(0.04f, 0.04f, 0.16f), Steel);
		MakePart(Cylinder, C + FVector(180.f, -300.f, 245.f), FRotator(0.f, 0.f, 90.f), FVector(0.10f, 0.10f, 0.08f), Steel);
		MakePart(Sphere, C + FVector(100.f, -220.f, 8.f), FRotator::ZeroRotator, FVector(0.13f, 0.13f, 0.02f), Dark);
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
		MakePart(Cube, C + FVector(0.f, 150.f, 35.f), FRotator::ZeroRotator, FVector(3.2f, 0.45f, 0.12f), Wood);
		MakePart(Cylinder, C + FVector(-130.f, 150.f, 18.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.35f), Steel);
		MakePart(Cylinder, C + FVector(130.f, 150.f, 18.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.35f), Steel);
		MakePart(Sphere, C + FVector(0.f, -80.f, 8.f), FRotator::ZeroRotator, FVector(0.16f, 0.16f, 0.02f), Dark);
		Rooms[Index].Opening = C + FVector(0.f, -80.f, 10.f);
		break;

	case 4: // restaurant kitchen
		MakePart(Cube, C + FVector(0.f, -350.f, 47.f), FRotator::ZeroRotator, FVector(5.0f, 0.65f, 0.94f), Steel);
		MakePart(Cube, C + FVector(-250.f, -340.f, 50.f), FRotator::ZeroRotator, FVector(1.4f, 0.60f, 0.05f), Dark, false);
		for (int32 i = 0; i < 4; ++i)
		{
			MakePart(Cylinder, C + FVector(-300.f + (i % 2) * 100.f, -360.f + (i / 2) * 40.f, 100.f),
				FRotator::ZeroRotator, FVector(0.16f, 0.16f, 0.02f), FLinearColor(0.35f, 0.10f, 0.02f), false);
		}
		MakePart(Cylinder, C + FVector(-300.f, -350.f, 125.f), FRotator::ZeroRotator, FVector(0.28f, 0.28f, 0.22f), Steel);
		MakePart(Cube, C + FVector(100.f, -340.f, 96.f), FRotator::ZeroRotator, FVector(1.1f, 0.42f, 0.10f), Dark);
		MakePart(Cylinder, C + FVector(100.f, -385.f, 125.f), FRotator::ZeroRotator, FVector(0.035f, 0.035f, 0.35f), Steel);
		for (int32 i = 0; i < 3; ++i)
		{
			MakePart(Cylinder, C + FVector(-180.f + i * 120.f, -395.f, 250.f), FRotator::ZeroRotator,
				FVector(0.18f, 0.18f, 0.10f), Steel, false);
		}
		Rooms[Index].Opening = C + FVector(100.f, -340.f, 102.f);
		break;

	case 5: // hotel bathroom
		MakePart(Cube, C + FVector(0.f, -230.f, 35.f), FRotator::ZeroRotator, FVector(2.0f, 1.0f, 0.70f), White);
		MakePart(Cube, C + FVector(0.f, -230.f, 60.f), FRotator::ZeroRotator, FVector(1.7f, 0.74f, 0.02f), FLinearColor(0.03f, 0.12f, 0.14f), false);
		MakePart(Cube, C + FVector(0.f, -230.f, 72.f), FRotator::ZeroRotator, FVector(2.05f, 1.02f, 0.05f), White, false);
		MakePart(Cylinder, C + FVector(0.f, -280.f, 52.f), FRotator::ZeroRotator, FVector(0.08f, 0.08f, 0.10f), Steel);
		MakePart(Cylinder, C + FVector(85.f, -285.f, 80.f), FRotator::ZeroRotator, FVector(0.04f, 0.04f, 0.28f), Steel);
		MakePart(Cylinder, C + FVector(85.f, -255.f, 96.f), FRotator(0.f, 0.f, 90.f), FVector(0.03f, 0.03f, 0.14f), Steel);
		MakePart(Sphere, C + FVector(85.f, -285.f, 108.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.05f), Steel);
		for (int32 i = 0; i < 6; ++i)
		{
			MakePart(Sphere, C + FVector(-55.f + i * 22.f, -240.f + (i % 2) * 12.f, 63.f), FRotator::ZeroRotator,
				FVector(0.22f, 0.18f, 0.02f), FLinearColor(0.50f, 0.52f, 0.50f), false);
		}
		MakePart(Cube, C + FVector(-260.f, -400.f, 200.f), FRotator::ZeroRotator, FVector(1.3f, 0.04f, 0.9f), FLinearColor(0.55f, 0.62f, 0.62f), false);
		Rooms[Index].Opening = C + FVector(0.f, -230.f, 62.f);
		break;

	case 6: // hospital washroom
		MakePart(Cube, C + FVector(120.f, -355.f, 45.f), FRotator::ZeroRotator, FVector(2.2f, 0.55f, 0.90f), White);
		MakePart(Cube, C + FVector(120.f, -340.f, 92.f), FRotator::ZeroRotator, FVector(1.0f, 0.38f, 0.10f), Dark);
		MakePart(Cylinder, C + FVector(120.f, -380.f, 115.f), FRotator::ZeroRotator, FVector(0.035f, 0.035f, 0.30f), Steel);
		MakePart(Cube, C + FVector(-220.f, -380.f, 190.f), FRotator::ZeroRotator, FVector(0.8f, 0.04f, 0.7f), FLinearColor(0.65f, 0.72f, 0.72f), false);
		MakePart(Cylinder, C + FVector(-220.f, -300.f, 40.f), FRotator::ZeroRotator, FVector(0.30f, 0.30f, 0.36f), White);
		Rooms[Index].Opening = C + FVector(120.f, -340.f, 98.f);
		break;

	case 7: // office break room
		MakePart(Cube, C + FVector(-120.f, -355.f, 45.f), FRotator::ZeroRotator, FVector(2.6f, 0.55f, 0.90f), FLinearColor(0.22f, 0.18f, 0.13f));
		MakePart(Cube, C + FVector(-120.f, -340.f, 92.f), FRotator::ZeroRotator, FVector(1.0f, 0.40f, 0.10f), Dark);
		MakePart(Cylinder, C + FVector(-120.f, -380.f, 115.f), FRotator::ZeroRotator, FVector(0.035f, 0.035f, 0.30f), Steel);
		MakePart(Cube, C + FVector(-300.f, -380.f, 160.f), FRotator::ZeroRotator, FVector(0.5f, 0.35f, 0.6f), FLinearColor(0.06f, 0.06f, 0.06f));
		MakePart(Cube, C + FVector(120.f, 120.f, 75.f), FRotator::ZeroRotator, FVector(1.6f, 0.9f, 0.06f), Wood);
		MakePart(Cylinder, C + FVector(120.f, 120.f, 36.f), FRotator::ZeroRotator, FVector(0.06f, 0.06f, 0.72f), Steel);
		MakePart(Cube, C + FVector(120.f, -20.f, 42.f), FRotator::ZeroRotator, FVector(0.45f, 0.45f, 0.08f), FLinearColor(0.12f, 0.12f, 0.14f));
		MakePart(Cube, C + FVector(120.f, 260.f, 42.f), FRotator::ZeroRotator, FVector(0.45f, 0.45f, 0.08f), FLinearColor(0.12f, 0.12f, 0.14f));
		Rooms[Index].Opening = C + FVector(-120.f, -340.f, 98.f);
		break;

	case 8: // morgue
		MakePart(Cube, C + FVector(-150.f, -150.f, 50.f), FRotator::ZeroRotator, FVector(2.0f, 0.75f, 0.95f), Steel);
		MakePart(Cube, C + FVector(160.f, -150.f, 50.f), FRotator::ZeroRotator, FVector(2.0f, 0.75f, 0.95f), Steel);
		MakePart(Cube, C + FVector(-150.f, -150.f, 102.f), FRotator::ZeroRotator, FVector(1.9f, 0.68f, 0.02f), White);
		MakePart(Cube, C + FVector(-150.f, -150.f, 108.f), FRotator::ZeroRotator, FVector(1.55f, 0.5f, 0.08f), White, false);
		MakePart(Sphere, C + FVector(-205.f, -150.f, 118.f), FRotator::ZeroRotator, FVector(0.13f, 0.13f, 0.10f), White, false);
		MakePart(Cube, C + FVector(-360.f, -400.f, 180.f), FRotator::ZeroRotator, FVector(1.2f, 0.05f, 0.7f), FLinearColor(0.35f, 0.40f, 0.40f), false);
		for (int32 i = 0; i < 4; ++i)
		{
			MakePart(Cylinder, C + FVector(60.f + i * 40.f, -380.f, 200.f), FRotator::ZeroRotator,
				FVector(0.06f, 0.06f, 0.22f), FLinearColor(0.30f, 0.45f, 0.40f), false);
		}
		MakePart(Sphere, C + FVector(0.f, -120.f, 8.f), FRotator::ZeroRotator, FVector(0.15f, 0.15f, 0.02f), Dark);
		Rooms[Index].Opening = C + FVector(0.f, -120.f, 10.f);
		break;

	default:
		break;
	}

	// The opening itself: always a dark hole in the fixture.
	if (Sphere)
	{
		MakePart(Sphere, Rooms[Index].Opening, FRotator::ZeroRotator, FVector(0.10f, 0.10f, 0.035f), Dark, false);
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
	for (int32 i = -2; i <= 2; ++i)
	{
		MakePart(Cube, C + FVector(i * 160.f, 0.f, 0.8f), FRotator::ZeroRotator, FVector(0.008f, 7.9f, 0.01f), Grout, false);
		MakePart(Cube, C + FVector(0.f, i * 160.f, 0.8f), FRotator::ZeroRotator, FVector(7.9f, 0.008f, 0.01f), Grout, false);
	}
	MakePart(Sphere, C + FVector(-310.f, -403.f, 48.f), FRotator::ZeroRotator, FVector(0.75f, 0.03f, 0.35f), FLinearColor(0.018f, 0.016f, 0.013f), false);
	MakePart(Sphere, C + FVector(300.f, -403.f, 30.f), FRotator::ZeroRotator, FVector(0.55f, 0.03f, 0.28f), FLinearColor(0.02f, 0.018f, 0.015f), false);
	MakePart(Sphere, C + FVector(-250.f, 220.f, 1.8f), FRotator::ZeroRotator, FVector(0.85f, 0.45f, 0.012f), FLinearColor(0.018f, 0.018f, 0.016f), false);

	// A bin, in most rooms.
	if (Type != 2)
	{
		MakePart(Cylinder, C + FVector(300.f, -320.f, 32.f), FRotator::ZeroRotator, FVector(0.19f, 0.19f, 0.64f), Steel);
	}

	switch (Type)
	{
	case 0: // toilet: mirror, towel, paper, shelf
		MakePart(Cube, C + FVector(0.f, -402.f, 165.f), FRotator::ZeroRotator, FVector(1.2f, 0.04f, 1.0f), Dark, false);
		MakePart(Cube, C + FVector(0.f, -399.f, 165.f), FRotator::ZeroRotator, FVector(1.05f, 0.02f, 0.86f), Glass, false);
		MakePart(Cylinder, C + FVector(-160.f, -392.f, 170.f), FRotator(90.f, 0.f, 0.f), FVector(0.035f, 0.035f, 0.75f), Steel);
		MakePart(Cube, C + FVector(-160.f, -390.f, 125.f), FRotator::ZeroRotator, FVector(0.75f, 0.10f, 0.75f), White, false);
		MakePart(Cylinder, C + FVector(70.f, -325.f, 82.f), FRotator(90.f, 0.f, 0.f), FVector(0.09f, 0.09f, 0.12f), White);
		MakePart(Cube, C + FVector(0.f, -180.f, 3.f), FRotator::ZeroRotator, FVector(1.7f, 1.0f, 0.02f), FLinearColor(0.18f, 0.12f, 0.10f), false);
		MakePart(Cube, C + FVector(-330.f, -402.f, 230.f), FRotator::ZeroRotator, FVector(0.8f, 0.05f, 0.55f), Dark, false);
		break;

	case 1: // kitchen: fridge, window, table, rug
		MakePart(Cube, C + FVector(300.f, -330.f, 90.f), FRotator::ZeroRotator, FVector(0.85f, 0.75f, 1.80f), FLinearColor(0.62f, 0.64f, 0.60f));
		MakePart(Cube, C + FVector(300.f, -368.f, 100.f), FRotator::ZeroRotator, FVector(0.02f, 0.04f, 0.10f), Dark, false);
		MakePart(Cube, C + FVector(-300.f, -403.f, 210.f), FRotator::ZeroRotator, FVector(1.7f, 0.04f, 1.2f), FLinearColor(0.05f, 0.10f, 0.16f), false);
		MakePart(Cube, C + FVector(-300.f, -399.f, 270.f), FRotator::ZeroRotator, FVector(1.9f, 0.05f, 0.08f), Wood, false);
		MakePart(Cube, C + FVector(0.f, 180.f, 78.f), FRotator::ZeroRotator, FVector(1.8f, 1.0f, 0.08f), Wood);
		MakePart(Cylinder, C + FVector(-60.f, 120.f, 38.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.76f), Steel);
		MakePart(Cylinder, C + FVector(60.f, 120.f, 38.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.76f), Steel);
		MakePart(Cube, C + FVector(-60.f, 260.f, 48.f), FRotator::ZeroRotator, FVector(0.5f, 0.5f, 0.06f), Wood);
		MakePart(Cube, C + FVector(60.f, 260.f, 48.f), FRotator::ZeroRotator, FVector(0.5f, 0.5f, 0.06f), Wood);
		MakePart(Cube, C + FVector(0.f, 155.f, 2.f), FRotator::ZeroRotator, FVector(2.2f, 1.4f, 0.02f), FLinearColor(0.22f, 0.08f, 0.06f), false);
		break;

	case 2: // shower: glass panel, bottles, bench, mat
		MakePart(Cube, C + FVector(300.f, -210.f, 120.f), FRotator::ZeroRotator, FVector(0.03f, 2.0f, 2.2f), Glass, false);
		MakePart(Cube, C + FVector(300.f, -110.f, 120.f), FRotator::ZeroRotator, FVector(0.06f, 0.06f, 2.2f), Steel, false);
		MakePart(Cube, C + FVector(180.f, -340.f, 150.f), FRotator::ZeroRotator, FVector(1.2f, 0.18f, 0.05f), White, false);
		for (int32 i = 0; i < 3; ++i)
		{
			MakePart(Cylinder, C + FVector(130.f + i * 45.f, -340.f, 165.f), FRotator::ZeroRotator,
				FVector(0.06f, 0.06f, 0.20f), FLinearColor(0.15f + i * 0.2f, 0.35f, 0.25f), false);
		}
		MakePart(Cube, C + FVector(180.f, -180.f, 3.f), FRotator::ZeroRotator, FVector(1.6f, 1.0f, 0.02f),
			FLinearColor(0.20f, 0.22f, 0.24f), false);
		MakePart(Cube, C + FVector(50.f, -330.f, 35.f), FRotator::ZeroRotator, FVector(0.9f, 0.35f, 0.08f), Wood);
		break;

	case 3: // locker room: posters, towels, second bench
		MakePart(Cube, C + FVector(-250.f, -403.f, 210.f), FRotator::ZeroRotator, FVector(1.1f, 0.04f, 0.75f), FLinearColor(0.35f, 0.30f, 0.12f), false);
		MakeSign(TEXT("GO TEAM"), C + FVector(-250.f, -398.f, 206.f), FRotator(0.f, 180.f, 0.f), 20.f, FColor(240, 210, 80));
		MakePart(Cube, C + FVector(180.f, 180.f, 35.f), FRotator::ZeroRotator, FVector(2.6f, 0.45f, 0.12f), Wood);
		MakePart(Cylinder, C + FVector(80.f, 180.f, 18.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.35f), Steel);
		MakePart(Cylinder, C + FVector(280.f, 180.f, 18.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.35f), Steel);
		for (int32 i = 0; i < 3; ++i)
		{
			MakePart(Cube, C + FVector(-60.f + i * 70.f, 160.f, 44.f), FRotator::ZeroRotator,
				FVector(0.35f, 0.25f, 0.06f), White, false);
		}
		MakePart(Cube, C + FVector(300.f, 300.f, 3.f), FRotator::ZeroRotator, FVector(1.0f, 0.7f, 0.02f),
			FLinearColor(0.15f, 0.18f, 0.20f), false);
		break;

	case 4: // restaurant: hood, prep table, plates, knife block
		MakePart(Cube, C + FVector(-250.f, -350.f, 260.f), FRotator::ZeroRotator, FVector(2.2f, 0.9f, 0.55f), Steel);
		MakePart(Cube, C + FVector(150.f, 110.f, 76.f), FRotator::ZeroRotator, FVector(2.0f, 0.9f, 0.08f), Steel);
		MakePart(Cylinder, C + FVector(60.f, 110.f, 38.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.76f), Steel);
		MakePart(Cylinder, C + FVector(240.f, 110.f, 38.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.76f), Steel);
		for (int32 i = 0; i < 4; ++i)
		{
			MakePart(Cylinder, C + FVector(200.f, -300.f, 30.f + i * 5.f), FRotator::ZeroRotator,
				FVector(0.22f, 0.22f, 0.03f), White, false);
		}
		MakePart(Cube, C + FVector(300.f, -300.f, 110.f), FRotator::ZeroRotator, FVector(0.15f, 0.30f, 0.25f), Dark);
		MakeSign(TEXT("SERVICE"), C + FVector(0.f, -398.f, 250.f), FRotator(0.f, 180.f, 0.f), 24.f, FColor(240, 90, 60));
		break;

	case 5: // hotel: vanity, mirror, candles, bath mat, bottle
		MakePart(Cube, C + FVector(-260.f, -355.f, 45.f), FRotator::ZeroRotator, FVector(1.4f, 0.55f, 0.90f), White);
		MakePart(Cube, C + FVector(-260.f, -399.f, 170.f), FRotator::ZeroRotator, FVector(1.1f, 0.04f, 0.9f), Dark, false);
		MakePart(Cube, C + FVector(-260.f, -396.f, 170.f), FRotator::ZeroRotator, FVector(0.95f, 0.02f, 0.8f), Glass, false);
		MakePart(Cylinder, C + FVector(60.f, -395.f, 185.f), FRotator(90.f, 0.f, 0.f), FVector(0.035f, 0.035f, 0.8f), FLinearColor(0.75f, 0.65f, 0.35f));
		MakePart(Cube, C + FVector(20.f, -399.f, 185.f), FRotator::ZeroRotator, FVector(0.05f, 0.12f, 0.05f), Steel);
		MakePart(Cube, C + FVector(100.f, -399.f, 185.f), FRotator::ZeroRotator, FVector(0.05f, 0.12f, 0.05f), Steel);
		for (int32 i = 0; i < 3; ++i)
		{
			MakePart(Cylinder, C + FVector(200.f + i * 30.f, -380.f, 70.f), FRotator::ZeroRotator,
				FVector(0.05f, 0.05f, 0.24f), White, false);
		}
		MakePart(Cylinder, C + FVector(250.f, -380.f, 50.f), FRotator::ZeroRotator, FVector(0.06f, 0.06f, 0.5f), FLinearColor(0.10f, 0.18f, 0.08f), false);
		MakePart(Cube, C + FVector(0.f, -160.f, 2.f), FRotator::ZeroRotator, FVector(1.8f, 1.1f, 0.02f), FLinearColor(0.45f, 0.42f, 0.35f), false);
		MakePart(Cube, C + FVector(-300.f, -400.f, 220.f), FRotator::ZeroRotator, FVector(1.6f, 0.05f, 1.1f), FLinearColor(0.05f, 0.08f, 0.12f), false);
		break;

	case 6: // hospital: cabinet, grab bar, dispenser, sign
		MakePart(Cube, C + FVector(180.f, -401.f, 190.f), FRotator::ZeroRotator, FVector(0.8f, 0.05f, 0.80f), White, false);
		MakePart(Cylinder, C + FVector(-60.f, -395.f, 170.f), FRotator(90.f, 0.f, 0.f), FVector(0.03f, 0.03f, 0.9f), Steel);
		MakePart(Cube, C + FVector(300.f, -398.f, 150.f), FRotator::ZeroRotator, FVector(0.4f, 0.06f, 0.5f), White, false);
		MakeSign(TEXT("WASH HANDS"), C + FVector(-250.f, -398.f, 230.f), FRotator(0.f, 180.f, 0.f), 18.f, FColor(120, 220, 250));
		MakePart(Cylinder, C + FVector(260.f, 260.f, 40.f), FRotator::ZeroRotator, FVector(0.30f, 0.30f, 0.36f), White);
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
		MakePart(Cylinder, C + FVector(-310.f, -390.f, 55.f), FRotator::ZeroRotator, FVector(0.18f, 0.18f, 0.9f), Steel);
		MakePart(Sphere, C + FVector(-310.f, -390.f, 115.f), FRotator::ZeroRotator, FVector(0.18f, 0.18f, 0.22f), FLinearColor(0.25f, 0.55f, 0.80f), false);
		MakePart(Cube, C + FVector(250.f, -400.f, 210.f), FRotator::ZeroRotator, FVector(1.4f, 0.04f, 1.0f), FLinearColor(0.05f, 0.08f, 0.12f), false);
		break;

	default:
		break;
	}
}
