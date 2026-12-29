#include "Victim.h"

#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SnakePawn.h"

static USoundWaveProcedural* MakeScreamWave(UObject* Outer, int32 Seed, bool bShort)
{
	const int32 Rate = 22050;
	const float Duration = bShort ? 0.32f : 1.35f;
	const int32 Num = FMath::Max(1, (int32)(Rate * Duration));
	TArray<int16> Pcm;
	Pcm.SetNumUninitialized(Num);
	FRandomStream Rng(Seed);
	float Phase = 0.f;

	for (int32 i = 0; i < Num; ++i)
	{
		const float T = i / (float)Rate;
		const float U = T / Duration;
		const float Env = FMath::Sin(PI * FMath::Clamp(U, 0.f, 1.f));
		const float F = bShort ? 120.f : (520.f + 390.f * FMath::Sin(2.f * PI * 5.5f * T))
			* FMath::Lerp(1.25f, 0.72f, U);
		Phase += 2.f * PI * F / Rate;
		const float Saw = 2.f * (Phase / (2.f * PI) - FMath::FloorToFloat(Phase / (2.f * PI) + 0.5f));
		const float Noise = Rng.FRandRange(-1.f, 1.f);
		const float S = ((bShort ? 0.25f : 0.55f) * Saw + 0.28f * Noise) * Env;
		Pcm[i] = (int16)(FMath::Clamp(S, -1.f, 1.f) * 30000.f);
	}

	USoundWaveProcedural* W = NewObject<USoundWaveProcedural>(Outer);
	W->SetSampleRate(Rate);
	W->NumChannels = 1;
	W->Duration = Duration;
	W->bLooping = false;
	W->QueueAudio((const uint8*)Pcm.GetData(), Pcm.Num() * sizeof(int16));
	return W;
}

AVictim::AVictim()
{
	PrimaryActorTick.bCanEverTick = true;

	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	Capsule->InitCapsuleSize(30.f, 88.f);
	Capsule->SetCollisionProfileName(TEXT("Pawn"));
	Capsule->SetGenerateOverlapEvents(true);
	RootComponent = Capsule;

	Skeleton = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Skeleton"));
	Skeleton->SetupAttachment(Capsule);
	Skeleton->SetRelativeLocation(FVector(0.f, 0.f, -88.f));
	Skeleton->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	Skeleton->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Skeleton->SetGenerateOverlapEvents(false);
	Skeleton->SetCastShadow(true);
}

void AVictim::Configure(const FString& InName, const FString& InBitePart, const FString& InBiteLine,
	const FVector& InHome, const FRotator& InFacing, bool bInFemale, const FLinearColor& InShirt)
{
	VictimName = InName;
	BitePart = InBitePart;
	BiteLine = InBiteLine;
	HomeLocation = InHome;
	HomeFacing = InFacing;
	bFemale = bInFemale;
	ShirtColor = InShirt;
}

void AVictim::BeginPlay()
{
	Super::BeginPlay();

	SetActorLocation(HomeLocation);
	SetActorRotation(HomeFacing);

	const TCHAR* MeshPath = bFemale
		? TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple")
		: TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple");

	USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, MeshPath);
	if (Mesh)
	{
		Skeleton->SetSkeletalMeshAsset(Mesh);
		Skeleton->SetAnimationMode(EAnimationMode::AnimationSingleNode);

		IdleAnim = LoadObject<UAnimSequence>(nullptr,
			TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
		JogAnim = LoadObject<UAnimSequence>(nullptr,
			TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd.MF_Unarmed_Jog_Fwd"));
		DeathAnim = LoadObject<UAnimSequence>(nullptr,
			TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01.MM_Death_Front_01"));

		if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr,
			TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
		{
			const FLinearColor SkinTone = bFemale
				? FLinearColor(0.68f, 0.50f, 0.38f) : FLinearColor(0.62f, 0.46f, 0.35f);
			for (int32 i = 0; i < Skeleton->GetNumMaterials(); ++i)
			{
				UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, this);
				if (MID)
				{
					MID->SetVectorParameterValue(TEXT("Color"), SkinTone);
					Skeleton->SetMaterial(i, MID);
				}
			}
		}
		AddClothes();

		PlayAnim(IdleAnim, true);
	}
	else
	{
		bFallback = true;
		BuildFallback(ShirtColor);
	}

	Shout = NewObject<UTextRenderComponent>(this);
	Shout->RegisterComponent();
	Shout->AttachToComponent(Capsule, FAttachmentTransformRules::KeepRelativeTransform);
	Shout->SetRelativeLocation(FVector(0.f, 0.f, 105.f));
	Shout->SetText(FText::FromString(TEXT("!")));
	Shout->SetTextRenderColor(FColor(255, 40, 30));
	Shout->SetWorldSize(42.f);
	Shout->SetHorizontalAlignment(EHTA_Center);
	Shout->SetVerticalAlignment(EVRTA_TextCenter);
	Shout->SetVisibility(false);

	RetargetTimer = FMath::FRandRange(0.5f, 1.5f);

	// 2026-12-29: the Character Library prototype. The kitchen's woman is Maya,
	// a MetaHuman from /Game/Characters/Maya, drawn by a nested BP_Maya actor.
	// The original mannequin stays as the hidden gameplay/fallback body.
	if (VictimName == TEXT("Maya"))
	{
		BuildMaya();
	}
}

void AVictim::BuildMaya()
{
	UClass* MayaClass = StaticLoadClass(AActor::StaticClass(), nullptr,
		TEXT("/Game/Characters/Maya/Maya/BP_Maya.BP_Maya_C"));
	UAnimSequence* Idle = LoadObject<UAnimSequence>(nullptr,
		TEXT("/Game/Characters/Maya/Animation/Retargeted/Mixamo_Unarmed_Idle_WithSkin_Anim.Mixamo_Unarmed_Idle_WithSkin_Anim"));
	if (!MayaClass || !Idle || !GetWorld())
	{
		UE_LOG(LogTemp, Warning, TEXT("HI: Maya class/idle missing (class=%s idle=%s); keeping the mannequin"),
			*GetNameSafe(MayaClass), *GetNameSafe(Idle));
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Actor = GetWorld()->SpawnActor<AActor>(MayaClass, GetActorTransform(), SpawnParams);
	if (!Actor)
	{
		UE_LOG(LogTemp, Warning, TEXT("HI: Maya BP failed to spawn; keeping the mannequin"));
		return;
	}
	Actor->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
	Actor->SetActorRelativeLocation(FVector(0.f, 0.f, -88.f));
	Actor->SetActorRelativeRotation(FRotator(0.f, -90.f, 0.f));

	TArray<USkeletalMeshComponent*> MayaComponents;
	Actor->GetComponents<USkeletalMeshComponent>(MayaComponents);
	for (USkeletalMeshComponent* Component : MayaComponents)
	{
		if (Component && Component->GetFName() == TEXT("Body"))
		{
			MayaBody = Component;
			break;
		}
	}
	if (!MayaBody)
	{
		UE_LOG(LogTemp, Warning, TEXT("HI: Maya BP has no Body component; keeping the mannequin"));
		Actor->Destroy();
		return;
	}

	// She is a visual stand-in for the victim, not a second collision body.
	TArray<UPrimitiveComponent*> MayaPrimitives;
	Actor->GetComponents<UPrimitiveComponent>(MayaPrimitives);
	for (UPrimitiveComponent* Primitive : MayaPrimitives)
	{
		if (Primitive)
		{
			Primitive->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Primitive->SetGenerateOverlapEvents(false);
		}
	}

	// Hide the whole mannequin, including the face/eye/hair static parts attached to it.
	if (Skeleton)
	{
		Skeleton->SetVisibility(false, true);
		Skeleton->SetHiddenInGame(true, true);
	}
	TArray<UStaticMeshComponent*> OldStatic;
	GetComponents<UStaticMeshComponent>(OldStatic);
	for (UStaticMeshComponent* Piece : OldStatic)
	{
		if (Piece)
		{
			Piece->SetVisibility(false, true);
			Piece->SetHiddenInGame(true, true);
		}
	}

	MayaIdleAnim = Idle;
	MayaJogAnim = LoadObject<UAnimSequence>(nullptr,
		TEXT("/Game/Characters/Maya/Animation/Retargeted/Mixamo_Jogging_WithSkin_Anim.Mixamo_Jogging_WithSkin_Anim"));
	MayaDeathAnim = LoadObject<UAnimSequence>(nullptr,
		TEXT("/Game/Characters/Maya/Animation/Retargeted/Mixamo_Death_WithSkin_Anim.Mixamo_Death_WithSkin_Anim"));
	MayaActor = Actor;
	bMaya = true;

	// The existing Panic/GetBitten calls keep working: PlayAnim now goes to MayaBody.
	IdleAnim = MayaIdleAnim;
	JogAnim = MayaJogAnim ? MayaJogAnim : MayaIdleAnim;
	DeathAnim = MayaDeathAnim ? MayaDeathAnim : MayaIdleAnim;
	PlayAnim(IdleAnim, true);

	UE_LOG(LogTemp, Display, TEXT("HI: kitchen woman is Maya MetaHuman (jog=%s death=%s)"),
		*GetNameSafe(JogAnim), *GetNameSafe(DeathAnim));
}

void AVictim::AddClothes()
{
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!Cylinder || !Sphere || !BaseMat || !Cube)
	{
		return;
	}

	auto AddPiece = [&](const TCHAR* BoneName, UStaticMesh* Mesh, const FVector& FallbackOffset,
		const FVector& Scale, const FLinearColor& Color) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* Piece = NewObject<UStaticMeshComponent>(this);
		Piece->RegisterComponent();
		Piece->SetStaticMesh(Mesh);
		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Piece->SetCastShadow(true);
		if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, this))
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
			Piece->SetMaterial(0, MID);
		}

		FVector Loc = Skeleton->GetBoneLocation(FName(BoneName));
		if (Loc.IsNearlyZero())
		{
			Loc = GetActorLocation() + FallbackOffset;
		}
		Piece->SetWorldLocation(Loc);
		Piece->SetWorldRotation(GetActorRotation());
		Piece->SetWorldScale3D(Scale);
		Piece->AttachToComponent(Skeleton, FAttachmentTransformRules::KeepWorldTransform, FName(BoneName));
		return Piece;
	};

	// Rigid shirt/pants cylinders read as tubes on a ragdoll; removed after the
	// second blind review (2026-12-28). Real clothing needs skinned character
	// meshes, recorded as open in QA-LOG.
	Hair = AddPiece(TEXT("head"), Sphere, FVector(0.f, 0.f, 65.f),
		FVector(0.22f, 0.22f, 0.10f), FLinearColor(0.05f, 0.035f, 0.02f));
	FVector H = Skeleton->GetBoneLocation(FName("head"));
	if (H.IsNearlyZero())
	{
		H = GetActorLocation() + FVector(0.f, 0.f, 65.f);
	}
	if (Hair)
	{
		Hair->SetWorldLocation(H + FVector(0.f, 0.f, 12.f));
	}

	// A minimal face: eyes and a mouth on the head bone, so the mannequin reads
	// as a person rather than a featureless block.
	const FVector Fwd = GetActorForwardVector();
	const FVector Right = GetActorRightVector();
	const FVector Up = GetActorUpVector();
	for (int32 s = -1; s <= 1; s += 2)
	{
		if (UStaticMeshComponent* Eye = AddPiece(TEXT("head"), Sphere, FVector(0.f, 0.f, 0.f),
			FVector(0.036f, 0.036f, 0.036f), FLinearColor(0.86f, 0.84f, 0.78f)))
		{
			Eye->SetWorldLocation(H + Fwd * 8.0f + Right * (s * 3.5f) + Up * 3.0f);
			FaceParts.Add(Eye);
		}
		if (UStaticMeshComponent* Pupil = AddPiece(TEXT("head"), Sphere, FVector(0.f, 0.f, 0.f),
			FVector(0.018f, 0.018f, 0.018f), FLinearColor(0.02f, 0.015f, 0.01f)))
		{
			Pupil->SetWorldLocation(H + Fwd * 9.0f + Right * (s * 3.5f) + Up * 3.0f);
			FaceParts.Add(Pupil);
		}
	}
	if (UStaticMeshComponent* Mouth = AddPiece(TEXT("head"), Cube, FVector(0.f, 0.f, 0.f),
		FVector(0.012f, 0.050f, 0.008f), FLinearColor(0.30f, 0.06f, 0.06f)))
	{
		Mouth->SetWorldLocation(H + Fwd * 9.5f - Up * 4.0f);
		FaceParts.Add(Mouth);
	}
}

void AVictim::PlayAnim(UAnimSequence* Anim, bool bLoop)
{
	if (bMaya && MayaBody && Anim)
	{
		MayaBody->PlayAnimation(Anim, bLoop);
		return;
	}
	if (Anim && Skeleton)
	{
		Skeleton->PlayAnimation(Anim, bLoop);
	}
}

void AVictim::BuildFallback(const FLinearColor& ShirtTint)
{
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!Sphere || !Cylinder || !BaseMat)
	{
		return;
	}

	auto Part = [&](UStaticMesh* Mesh, FVector Loc, FRotator Rot, FVector Scale, FLinearColor Color) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* P = NewObject<UStaticMeshComponent>(this);
		P->RegisterComponent();
		P->AttachToComponent(Capsule, FAttachmentTransformRules::KeepRelativeTransform);
		P->SetStaticMesh(Mesh);
		P->SetRelativeLocation(Loc);
		P->SetRelativeRotation(Rot);
		P->SetRelativeScale3D(Scale);
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->SetCastShadow(true);
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, this);
		if (MID)
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
			P->SetMaterial(0, MID);
		}
		FallbackParts.Add(P);
		return P;
	};

	const FLinearColor Skin(0.62f, 0.47f, 0.36f);
	const FLinearColor Trousers(0.10f, 0.11f, 0.16f);
	const FLinearColor HairColor(0.035f, 0.025f, 0.02f);

	Part(Cylinder, FVector(0.f, 0.f, -30.f), FRotator::ZeroRotator, FVector(0.28f, 0.20f, 0.30f), Trousers);
	Part(Cylinder, FVector(0.f, 0.f, 5.f), FRotator::ZeroRotator, FVector(0.30f, 0.22f, 0.62f), ShirtTint);
	Part(Sphere, FVector(0.f, 0.f, 62.f), FRotator::ZeroRotator, FVector(0.15f, 0.14f, 0.17f), Skin);
	Part(Sphere, FVector(-2.f, 0.f, 70.f), FRotator::ZeroRotator, FVector(0.148f, 0.13f, 0.10f), HairColor);
	Part(Cylinder, FVector(-14.f, 0.f, -60.f), FRotator::ZeroRotator, FVector(0.10f, 0.10f, 0.42f), Trousers);
	Part(Cylinder, FVector(14.f, 0.f, -60.f), FRotator::ZeroRotator, FVector(0.10f, 0.10f, 0.42f), Trousers);
	LeftArm = Part(Cylinder, FVector(-33.f, 0.f, 2.f), FRotator::ZeroRotator, FVector(0.075f, 0.075f, 0.42f), ShirtTint);
	RightArm = Part(Cylinder, FVector(33.f, 0.f, 2.f), FRotator::ZeroRotator, FVector(0.075f, 0.075f, 0.42f), ShirtTint);
	Part(Sphere, FVector(-33.f, 0.f, -20.f), FRotator::ZeroRotator, FVector(0.045f, 0.045f, 0.055f), Skin);
	Part(Sphere, FVector(33.f, 0.f, -20.f), FRotator::ZeroRotator, FVector(0.045f, 0.045f, 0.055f), Skin);
}

void AVictim::Panic()
{
	if (bBitten)
	{
		return;
	}
	bPanicking = true;
	PanicDelay = 2.2f;
	PlayAnim(JogAnim, true);
	if (Shout)
	{
		Shout->SetVisibility(true);
	}
	if (USoundWaveProcedural* Scream = MakeScreamWave(this, FMath::Rand(), false))
	{
		UGameplayStatics::PlaySoundAtLocation(this, Scream, GetActorLocation(), 1.0f,
			FMath::FRandRange(0.85f, 1.15f));
	}
	Retarget();
}

void AVictim::Retarget()
{
	// Run away from the middle of the room, then pick a point in that direction.
	const FVector Away = (GetActorLocation() - HomeLocation).GetSafeNormal();
	const FVector Dir = (Away.SizeSquared() > 0.01f)
		? Away
		: FVector(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f), 0.f).GetSafeNormal();

	const FVector Candidate = HomeLocation + Dir * FMath::FRandRange(160.f, 300.f);
	MoveTarget = FVector(Candidate.X, Candidate.Y, GetActorLocation().Z);
	RetargetTimer = FMath::FRandRange(0.7f, 1.6f);
}

void AVictim::GetBitten()
{
	if (bBitten)
	{
		return;
	}
	bBitten = true;
	bPanicking = false;
	if (Shout)
	{
		Shout->SetVisibility(false);
	}
	if (USoundWaveProcedural* Yelp = MakeScreamWave(this, FMath::Rand(), true))
	{
		UGameplayStatics::PlaySoundAtLocation(this, Yelp, GetActorLocation(), 1.3f,
			FMath::FRandRange(0.75f, 1.0f));
	}

	if (bMaya)
	{
		// The MetaHuman death clip plays on her own body; do not ragdoll the hidden
		// mannequin or collapse the whole capsule (that would move her face as well).
		PlayAnim(DeathAnim, false);
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	else if (!bFallback && Skeleton)
	{
		PlayAnim(DeathAnim, false);
		Skeleton->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Skeleton->SetCollisionProfileName(TEXT("Ragdoll"));
		Skeleton->SetSimulatePhysics(true);
		Skeleton->AddImpulse(FVector(FMath::FRandRange(-150.f, 150.f), FMath::FRandRange(-150.f, 150.f), 420.f), NAME_None, true);
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	else
	{
		// Comic collapse.
		SetActorRotation(FRotator(0.f, GetActorRotation().Yaw, 78.f));
		SetActorLocation(GetActorLocation() - FVector(0.f, 0.f, 60.f));
	}
}

void AVictim::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bBitten)
	{
		return;
	}

	if (bPanicking)
	{
		if (PanicDelay > 0.f)
		{
			PanicDelay -= DeltaSeconds;
			return;
		}

		RetargetTimer -= DeltaSeconds;
		const FVector Delta = MoveTarget - GetActorLocation();
		if (RetargetTimer <= 0.f || Delta.SizeSquared2D() < 40.f * 40.f)
		{
			Retarget();
		}

		const FVector Dir = (MoveTarget - GetActorLocation()).GetSafeNormal2D();
		if (!Dir.IsNearlyZero())
		{
			AddActorWorldOffset(Dir * Speed * DeltaSeconds, true);
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.f, Dir.Rotation().Yaw, 0.f), DeltaSeconds, 7.f));
		}

		// Keep the panic inside this room.
		FVector Loc = GetActorLocation();
		Loc.X = FMath::Clamp(Loc.X, HomeLocation.X - 320.f, HomeLocation.X + 320.f);
		Loc.Y = FMath::Clamp(Loc.Y, HomeLocation.Y - 320.f, HomeLocation.Y + 320.f);
		SetActorLocation(Loc);

		if (bFallback)
		{
			const float Swing = FMath::Sin(GetWorld()->GetTimeSeconds() * 12.f) * 55.f;
			if (LeftArm) { LeftArm->SetRelativeRotation(FRotator(Swing, 0.f, 0.f)); }
			if (RightArm) { RightArm->SetRelativeRotation(FRotator(-Swing, 0.f, 0.f)); }
		}
	}

	if (Shout && Shout->IsVisible())
	{
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			if (APawn* P = PC->GetPawn())
			{
				const FVector ToCam = P->GetActorLocation() - Shout->GetComponentLocation();
				Shout->SetWorldRotation(ToCam.Rotation());
			}
		}
	}
}
