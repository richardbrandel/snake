#include "Victim.h"
#include "PriyaDress.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Components/AudioComponent.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimInstance.h"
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
#include "Misc/CommandLine.h"
#include "TimerManager.h"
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

static bool PlayKitchenCue(AVictim* Speaker, const FString& Cue)
{
	TArray<uint8> Data;
	if (!FFileHelper::LoadFileToArray(Data, *(FPaths::ProjectContentDir() / TEXT("KitchenAudio") / (Cue + TEXT(".pcm")))) || Data.IsEmpty()) return false;
	auto* Wave = NewObject<USoundWaveProcedural>();
	Wave->SetSampleRate(22050);
	Wave->NumChannels = 1;
	Wave->Duration = Data.Num()/44100.f;
	Wave->bLooping = false;
	Wave->QueueAudio(Data.GetData(), Data.Num());
	// Keep dialogue independent of the chase camera and stop the procedural
	// stream explicitly: underflow alone can keep rendering silence indefinitely.
	auto* Audio = UGameplayStatics::SpawnSound2D(Speaker, Wave, .85f);
	UE_LOG(LogTemp,Display,TEXT("KITCHEN CUE %s seconds=%.3f playing=%d"),*Cue,Wave->Duration,Audio && Audio->IsPlaying());
	if (!Audio) return false;
	FTimerHandle Stop;
	Speaker->GetWorldTimerManager().SetTimer(Stop, Audio, &UAudioComponent::Stop, Wave->Duration+.12f, false);
	return true;
}

AVictim::AVictim()
{
	PrimaryActorTick.bCanEverTick = true;

	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	// Keep visual feet at origin-88, with 2 cm clearance below the collider.
	Capsule->InitCapsuleSize(30.f, 86.f);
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

void AVictim::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (MayaActor) MayaActor->Destroy();
	Super::EndPlay(EndPlayReason);
}

void AVictim::BeginPlay()
{
	Super::BeginPlay();

	SetActorLocation(HomeLocation);
	SetActorRotation(HomeFacing);
	bMovementDebug = FParse::Param(FCommandLine::Get(), TEXT("SnakeMovementDebug"));
	RetargetTimer = FMath::FRandRange(0.5f, 1.5f);
	if (BuildCharacter()) return;
	UE_LOG(LogTemp, Error, TEXT("SNAKE CAST FALLBACK name=%s"), *VictimName);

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

}

bool AVictim::BuildCharacter()
{
	const bool bLegacyMaya = VictimName == TEXT("Maya");
	// Controlled diagnostic A/B: retain the stock outfit on this process only.
	const bool bUseStockOutfit = FPlatformMisc::GetEnvironmentVariable(TEXT("SNAKE_STOCK_OUTFIT")) == TEXT("1");
	const FString Root = bLegacyMaya ? TEXT("/Game/Characters/Maya/Maya")
		: FString::Printf(TEXT("/Game/Characters/SnakeCast/%s"), *VictimName);
	const FString ClassPath = FString::Printf(TEXT("%s/BP_%s.BP_%s_C"), *Root, *VictimName, *VictimName);
	const FString IdlePath = bLegacyMaya
		? TEXT("/Game/Characters/Maya/Animation/Retargeted/Mixamo_Unarmed_Idle_WithSkin_Anim.Mixamo_Unarmed_Idle_WithSkin_Anim")
		: Root + TEXT("/Animation/Idle.Idle");
	UClass* MayaClass = StaticLoadClass(AActor::StaticClass(), nullptr, *ClassPath);
	UAnimSequence* Idle = LoadObject<UAnimSequence>(nullptr, *IdlePath);
	if (!MayaClass || !Idle || !GetWorld())
	{
		UE_LOG(LogTemp, Warning, TEXT("SNAKE CAST missing name=%s class=%s idle=%s"),
			*VictimName, *GetNameSafe(MayaClass), *GetNameSafe(Idle));
		return false;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Actor = GetWorld()->SpawnActor<AActor>(MayaClass, GetActorTransform(), SpawnParams);
	if (!Actor)
	{
		UE_LOG(LogTemp, Warning, TEXT("SNAKE CAST failed to spawn %s"), *VictimName);
		return false;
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
		UE_LOG(LogTemp, Warning, TEXT("SNAKE CAST missing Body component %s"), *VictimName);
		Actor->Destroy();
		return false;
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
	const FString JogPath = bLegacyMaya
		? TEXT("/Game/Characters/Maya/Animation/Retargeted/Mixamo_Jogging_WithSkin_Anim.Mixamo_Jogging_WithSkin_Anim")
		: Root + TEXT("/Animation/Jog.Jog");
	MayaJogAnim = LoadObject<UAnimSequence>(nullptr, *JogPath);
	MayaActor = Actor;
	bMaya = true;

	// The existing Panic/GetBitten calls keep working: PlayAnim now goes to MayaBody.
	IdleAnim = MayaIdleAnim;
	JogAnim = MayaJogAnim ? MayaJogAnim : MayaIdleAnim;
	DeathAnim = MayaDeathAnim ? MayaDeathAnim : MayaIdleAnim;
	PlayAnim(IdleAnim, true);

	// Body is now driven by our single-node player, not the assembled BP's
	// animation graph. Make the fitted outfit consume Body's final bone pose
	// directly instead of leaving its independent outfit ABP in the rest pose.
	// The generated component is commonly named "SkeletalMesh", not "Outfits".
	MayaBody->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	bool bUsingWorkwear = false;
	const bool bClothingDebug = FParse::Param(FCommandLine::Get(), TEXT("SnakeClothingDebug"));
	TMap<FName, FString> OriginalOutfitMeshes;
	for (USkeletalMeshComponent* Component : MayaComponents)
	{
		if (!Component || Component == MayaBody) continue;
		if (IsKitchen() && Component->GetFName() == TEXT("Face"))
		{
			Face = Component;
			Face->SetForcedLOD(1);
			Face->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		}
		const FString MeshName = GetNameSafe(Component->GetSkeletalMeshAsset());
		const bool bOutfit = MeshName.EndsWith(TEXT("_Outfits"))
			|| Component->GetFName() == TEXT("Outfits");
		if (!bOutfit) continue; // Face keeps its own facial animation blueprint.
		if (bClothingDebug)
		{
			OriginalOutfitMeshes.Add(Component->GetFName(), GetPathNameSafe(Component->GetSkeletalMeshAsset()));
		}

		if (!bLegacyMaya && !bUseStockOutfit)
		{
			FString OutfitSuffix = TEXT("WorkwearV2");
			FParse::Value(FCommandLine::Get(), TEXT("SnakeWorkwearSuffix="), OutfitSuffix);
			const FString WorkwearPath = FString::Printf(TEXT("%s/Clothing/SKM_%s_%s.SKM_%s_%s"),
				*Root, *VictimName, *OutfitSuffix, *VictimName, *OutfitSuffix);
			if (USkeletalMesh* Workwear = LoadObject<USkeletalMesh>(nullptr, *WorkwearPath, nullptr, LOAD_NoWarn | LOAD_Quiet))
			{
				Component->SetSkeletalMeshAsset(Workwear);
				// The added shoe slots must use the new mesh's own materials,
				// not overrides left over from the original two-piece outfit.
				Component->EmptyOverrideMaterials();
				bUsingWorkwear = true;
			}
		}

		Component->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		Component->SetDisablePostProcessBlueprint(true);
		Component->SuspendClothingSimulation(); // First-pass clothes are skinned, not Chaos cloth.
		Component->AttachToComponent(MayaBody, FAttachmentTransformRules::SnapToTargetIncludingScale);
		Component->SetRelativeTransform(FTransform::Identity);
		Component->SetLeaderPoseComponent(MayaBody, true, false);
		Component->AddTickPrerequisiteComponent(MayaBody);
		Component->bUseBoundsFromLeaderPoseComponent = false; // Outfit extends beyond cropped body geometry.
		Component->bSyncAttachParentLOD = true;
		UE_LOG(LogTemp, Display, TEXT("SNAKE CLOTHES name=%s component=%s mesh=%s leader=%s relative=%s"),
			*VictimName, *Component->GetName(), *GetNameSafe(Component->GetSkeletalMeshAsset()),
			*MayaBody->GetName(), *Component->GetRelativeTransform().ToString());
	}
	if (bUsingWorkwear)
	{
		// Workwear currently has one LOD. For acceptance captures keep all Body
		// bones available and prevent the generated LODSync tick overriding this.
		// This affects this spawned actor only; original assets remain untouched.
		TArray<UActorComponent*> ActorComponents;
		Actor->GetComponents(ActorComponents);
		for (UActorComponent* Component : ActorComponents)
		{
			if (Component && Component->GetClass()->GetName() == TEXT("LODSyncComponent"))
			{
				Component->SetComponentTickEnabled(false);
			}
		}
		MayaBody->SetForcedLOD(1); // API is one-based: 1 means mesh LOD0.
		for (USkeletalMeshComponent* Component : MayaComponents)
		{
			if (Component && Component->LeaderPoseComponent.Get() == MayaBody)
			{
				Component->SetForcedLOD(1);
			}
		}
	}

	if (bClothingDebug)
	{
		const TWeakObjectPtr<AActor> WeakVisualActor(Actor);
		const TWeakObjectPtr<USkeletalMeshComponent> WeakBody(MayaBody);
		const FString DebugName = VictimName;
		const auto DumpClothingState = [WeakVisualActor, WeakBody, DebugName, OriginalOutfitMeshes](const TCHAR* Phase)
		{
			AActor* VisualActor = WeakVisualActor.Get();
			USkeletalMeshComponent* Body = WeakBody.Get();
			if (!VisualActor || !Body) return;
			TArray<USkeletalMeshComponent*> Components;
			VisualActor->GetComponents<USkeletalMeshComponent>(Components);
			for (USkeletalMeshComponent* Component : Components)
			{
				if (!Component || (Component != Body && !OriginalOutfitMeshes.Contains(Component->GetFName()))) continue;
				const FString* OriginalMesh = OriginalOutfitMeshes.Find(Component->GetFName());
				UE_LOG(LogTemp, Display, TEXT("SNAKE CLOTHING DEBUG phase=%s name=%s comp=%s original=%s current=%s leader=%s parent=%s animMode=%d animClass=%s forcedLOD=%d predictedLOD=%d poseBuffer=%d boneRevision=%u disablePost=%d pause=%d noSkeletonUpdate=%d relative=%s world=%s"),
					Phase, *DebugName, *Component->GetName(), OriginalMesh ? **OriginalMesh : TEXT("Body"),
					*GetPathNameSafe(Component->GetSkeletalMeshAsset()), *GetNameSafe(Component->LeaderPoseComponent.Get()),
					*GetNameSafe(Component->GetAttachParent()), static_cast<int32>(Component->GetAnimationMode()),
					*GetNameSafe(Component->GetAnimClass()), Component->GetForcedLOD(), Component->GetPredictedLODLevel(),
					Component->GetNumComponentSpaceTransforms(), Component->GetBoneTransformRevisionNumber(),
					Component->GetDisablePostProcessBlueprint() ? 1 : 0, Component->bPauseAnims ? 1 : 0,
					Component->bNoSkeletonUpdate ? 1 : 0, *Component->GetRelativeTransform().ToString(),
					*Component->GetComponentTransform().ToString());
				UAnimInstance* PostProcess = Component->GetPostProcessInstance();
				UE_LOG(LogTemp, Display, TEXT("SNAKE CLOTHING POST phase=%s name=%s comp=%s configuredClass=%s instance=%s instanceClass=%s disabled=%d lodGate=%d evaluateGate=%d updateGate=%d initialized=%d updateCounter=%d everUpdated=%d needsUpdate=%d requiredCount=%d fillRequiredCount=%d"),
					Phase, *DebugName, *Component->GetName(),
					*GetNameSafe(Component->GetPostProcessAnimBPClassToBeUsed().Get()), *GetNameSafe(PostProcess),
					*GetNameSafe(PostProcess ? PostProcess->GetClass() : nullptr),
					Component->GetDisablePostProcessBlueprint() ? 1 : 0,
					Component->ShouldEvaluatePostProcessAnimBP() ? 1 : 0,
					Component->ShouldEvaluatePostProcessInstance() ? 1 : 0,
					Component->ShouldUpdatePostProcessInstance() ? 1 : 0,
					PostProcess && PostProcess->IsInitialized() ? 1 : 0,
					PostProcess ? static_cast<int32>(PostProcess->GetUpdateCounter().Get()) : -1,
					PostProcess && PostProcess->GetUpdateCounter().HasEverBeenUpdated() ? 1 : 0,
					PostProcess && PostProcess->NeedsUpdate() ? 1 : 0,
					Component->RequiredBones.Num(), Component->FillComponentSpaceTransformsRequiredBones.Num());
				const FName Bones[] = { TEXT("spine_04"), TEXT("spine_05"), TEXT("clavicle_l"), TEXT("upperarm_l"),
					TEXT("lowerarm_l"), TEXT("hand_l"), TEXT("clavicle_r"), TEXT("upperarm_r"), TEXT("lowerarm_r"), TEXT("hand_r"),
					TEXT("upperarm_twistCor_01_l"), TEXT("upperarm_twistCor_02_l"), TEXT("upperarm_bicep_l"), TEXT("upperarm_tricep_l"),
					TEXT("upperarm_out_l"), TEXT("upperarm_fwd_l"), TEXT("upperarm_bck_l"), TEXT("upperarm_in_l"),
					TEXT("lowerarm_fwd_l"), TEXT("lowerarm_out_l"), TEXT("spine_04_latissimus_l"), TEXT("clavicle_scap_l"), TEXT("clavicle_out_l"),
					TEXT("upperarm_twistCor_01_r"), TEXT("upperarm_twistCor_02_r"), TEXT("upperarm_bicep_r"), TEXT("upperarm_tricep_r"),
					TEXT("upperarm_out_r"), TEXT("upperarm_fwd_r"), TEXT("upperarm_bck_r"), TEXT("upperarm_in_r"),
					TEXT("lowerarm_fwd_r"), TEXT("lowerarm_out_r"), TEXT("spine_04_latissimus_r"), TEXT("clavicle_scap_r"), TEXT("clavicle_out_r") };
				for (const FName Bone : Bones)
				{
					const int32 Index = Component->GetBoneIndex(Bone);
					const int32 BodyIndex = Body->GetBoneIndex(Bone);
					if (Index == INDEX_NONE || BodyIndex == INDEX_NONE)
					{
						UE_LOG(LogTemp, Display, TEXT("SNAKE CLOTHING BONE phase=%s name=%s comp=%s bone=%s index=%d bodyIndex=%d MISSING"),
							Phase, *DebugName, *Component->GetName(), *Bone.ToString(), Index, BodyIndex);
						continue;
					}
					// Socket query intentionally resolves the actual leader mapping.
					// Also log raw-buffer count/state above: followers can have no own
					// pose buffer, so equal queried poses alone do not prove GPU skinning.
					const FTransform Pose = Component->GetSocketTransform(Bone, RTS_Component);
					const FTransform BodyPose = Body->GetSocketTransform(Bone, RTS_Component);
					const double PositionDelta = FVector::Distance(Pose.GetTranslation(), BodyPose.GetTranslation());
					const double RotationDelta = FMath::RadiansToDegrees(Pose.GetRotation().AngularDistance(BodyPose.GetRotation()));
					const double ScaleDelta = FVector::Distance(Pose.GetScale3D(), BodyPose.GetScale3D());
					UE_LOG(LogTemp, Display, TEXT("SNAKE CLOTHING BONE phase=%s name=%s comp=%s bone=%s index=%d bodyIndex=%d componentPose=%s bodyPose=%s deltaCm=%.6f deltaDeg=%.6f deltaScale=%.6f"),
						Phase, *DebugName, *Component->GetName(), *Bone.ToString(), Index, BodyIndex,
						*Pose.ToString(), *BodyPose.ToString(), PositionDelta, RotationDelta, ScaleDelta);
					const TArray<FTransform>& Raw = Component->GetComponentSpaceTransforms();
					const TArray<FTransform>& BodyRaw = Body->GetComponentSpaceTransforms();
					const bool bRawValid = Raw.IsValidIndex(Index);
					const bool bBodyRawValid = BodyRaw.IsValidIndex(BodyIndex);
					const FString RawPose = bRawValid ? Raw[Index].ToString() : TEXT("NO_OWN_BUFFER");
					const FString BodyRawPose = bBodyRawValid ? BodyRaw[BodyIndex].ToString() : TEXT("NO_BODY_BUFFER");
					UE_LOG(LogTemp, Display, TEXT("SNAKE CLOTHING RAW phase=%s name=%s comp=%s bone=%s required=%d fillRequired=%d bodyRequired=%d bodyFillRequired=%d rawValid=%d bodyRawValid=%d raw=%s bodyRaw=%s"),
						Phase, *DebugName, *Component->GetName(), *Bone.ToString(),
						Component->RequiredBones.Contains(static_cast<FBoneIndexType>(Index)) ? 1 : 0,
						Component->FillComponentSpaceTransformsRequiredBones.Contains(static_cast<FBoneIndexType>(Index)) ? 1 : 0,
						Body->RequiredBones.Contains(static_cast<FBoneIndexType>(BodyIndex)) ? 1 : 0,
						Body->FillComponentSpaceTransformsRequiredBones.Contains(static_cast<FBoneIndexType>(BodyIndex)) ? 1 : 0,
						bRawValid ? 1 : 0, bBodyRawValid ? 1 : 0, *RawPose, *BodyRawPose);
				}
			}
		};
		DumpClothingState(TEXT("initial"));
		FTimerHandle DebugTimer;
		GetWorld()->GetTimerManager().SetTimer(DebugTimer,
			FTimerDelegate::CreateWeakLambda(this, [DumpClothingState]() { DumpClothingState(TEXT("after2s")); }), 2.f, false);
	}

	if (VictimName == TEXT("Priya")) Dress = PriyaDress::Create(MayaBody);
	UE_LOG(LogTemp, Display, TEXT("SNAKE CAST name=%s body=%s idle=%s jog=%s"),
		*VictimName, *GetNameSafe(MayaBody->GetSkeletalMeshAsset()), *GetNameSafe(IdleAnim), *GetNameSafe(JogAnim));
	return true;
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
		MayaBody->SetPlayRate(1.f);
		return;
	}
	if (Anim && Skeleton)
	{
		Skeleton->PlayAnimation(Anim, bLoop);
		Skeleton->SetPlayRate(1.f);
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
	// A restored bite remains persistent, but must not prevent a new retreat.
	bPanicking = true;
	// A person first registers the animal, then moves. Never loop a running
	// animation during the stationary reaction interval.
	PanicDelay = bBitten ? 0.65f : FMath::FRandRange(0.65f, 1.25f);
	CurrentSpeed = 0.f;
	bPlayingJog = false;
	PlayAnim(IdleAnim, true);
	// The sink traversal takes four seconds. Give the player time to aim.
	if (IsKitchen() && !bBitten) PanicDelay = bFemale ? 6.3f : 7.f;
	if (IsKitchen())
	{
		if (bFemale) PlayKitchenCue(this, TEXT("Alarm"));
	}
	else if (USoundWaveProcedural* Scream = MakeScreamWave(this, FMath::Rand(), false))
	{
		UGameplayStatics::PlaySoundAtLocation(this, Scream, GetActorLocation(), 1.0f,
			FMath::FRandRange(0.85f, 1.15f));
	}
	FollowFloorSupport();
	Retarget();
	if (bMovementDebug)
	{
		UE_LOG(LogTemp, Display, TEXT("SNAKE MOVE PANIC name=%s bitten=%d location=%s bottom=%.3f delay=%.3f"),
			*VictimName, bBitten ? 1 : 0, *GetActorLocation().ToString(),
			GetActorLocation().Z - Capsule->GetScaledCapsuleHalfHeight(), PanicDelay);
	}
}

void AVictim::FollowFloorSupport()
{
	// Short vertical probe of the whole capsule follows the tray edge without
	// dropping through it. Never search up to counter/table height or ignore walls.
	constexpr float Clearance = 2.f;
	constexpr float MaxStep = 12.f;
	const FVector Here = GetActorLocation();
	FCollisionQueryParams Query(SCENE_QUERY_STAT(VictimSupport), false, this);
	if (MayaActor) Query.AddIgnoredActor(MayaActor);
	FHitResult Support;
	const bool bHit = GetWorld()->SweepSingleByChannel(Support,
		Here + FVector(0.f, 0.f, MaxStep), Here - FVector(0.f, 0.f, MaxStep + Clearance), FQuat::Identity,
		ECC_Pawn, FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(), Capsule->GetScaledCapsuleHalfHeight()), Query);
	const float Adjustment = bHit ? Support.Location.Z + Clearance - Here.Z : 0.f;
	const bool bUsable = bHit && !Support.bStartPenetrating && Support.ImpactNormal.Z >= .7f
		&& FMath::Abs(Adjustment) <= MaxStep;
	FHitResult MoveHit;
	if (bUsable && FMath::Abs(Adjustment) > .05f)
	{
		AddActorWorldOffset(FVector(0.f, 0.f, Adjustment), true, &MoveHit);
	}
	if (bMovementDebug && GetWorld()->GetTimeSeconds() >= NextSupportLogTime)
	{
		NextSupportLogTime = GetWorld()->GetTimeSeconds() + 1.f;
		UE_LOG(LogTemp, Display, TEXT("SNAKE MOVE SUPPORT name=%s usable=%d actor=%s comp=%s startPen=%d time=%.4f depth=%.3f normal=%s requestedZ=%.3f actualZ=%.3f blocked=%d"),
			*VictimName, bUsable ? 1 : 0, *GetNameSafe(Support.GetActor()), *GetNameSafe(Support.GetComponent()),
			Support.bStartPenetrating ? 1 : 0, Support.Time, Support.PenetrationDepth, *Support.ImpactNormal.ToString(),
			Adjustment, GetActorLocation().Z - Here.Z, MoveHit.bBlockingHit ? 1 : 0);
	}
}

void AVictim::Retarget()
{
	const FVector Here = GetActorLocation();
	const APawn* Threat = UGameplayStatics::GetPlayerPawn(this, 0);
	FVector Away = Threat ? (Here - Threat->GetActorLocation()).GetSafeNormal2D() : GetActorForwardVector();
	if (Away.IsNearlyZero()) Away = GetActorForwardVector();
	FCollisionQueryParams Query(SCENE_QUERY_STAT(VictimEscape), false, this);
	if (MayaActor) Query.AddIgnoredActor(MayaActor);
	MoveTarget = Here;
	float BestDistance = 0.f;
	const bool bLog = bMovementDebug && GetWorld()->GetTimeSeconds() >= NextEscapeLogTime;
	if (bLog) NextEscapeLogTime = GetWorld()->GetTimeSeconds() + 1.f;
	// Search clear escape directions rather than repeatedly pushing into furniture.
	for (const float Angle : {0.f, 35.f, -35.f, 70.f, -70.f, 110.f, -110.f, 180.f})
	{
		// Backtrack only if all preferred rays provide less than a useful step.
		if (Angle == 180.f && FVector::DistSquared2D(Here, MoveTarget) >= FMath::Square(40.f)) continue;
		const FVector Dir = Away.RotateAngleAxis(Angle, FVector::UpVector);
		FVector Candidate = Here + Dir * 210.f;
		Candidate.X = FMath::Clamp(Candidate.X, RoomCenter.X - 345.f, RoomCenter.X + 345.f);
		Candidate.Y = FMath::Clamp(Candidate.Y, RoomCenter.Y - 345.f, RoomCenter.Y + 345.f);
		FHitResult Hit;
		if (GetWorld()->SweepSingleByChannel(Hit, Here, Candidate, FQuat::Identity,
			ECC_Pawn, FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius() + 1.f, Capsule->GetScaledCapsuleHalfHeight()), Query))
		{
			Candidate = FMath::Lerp(Here, Candidate, FMath::Max(0.f, Hit.Time - 0.08f));
		}
		const float Distance = FVector::DistSquared2D(Here, Candidate);
		const float Score = Distance * (1.f - FMath::Abs(Angle) / 220.f);
		if (Score > BestDistance) { BestDistance = Score; MoveTarget = Candidate; }
		if (bLog)
		{
			UE_LOG(LogTemp, Display, TEXT("SNAKE MOVE RAY name=%s angle=%.0f distance=%.3f actor=%s comp=%s blocked=%d startPen=%d time=%.4f depth=%.3f normal=%s"),
				*VictimName, Angle, FMath::Sqrt(Distance), *GetNameSafe(Hit.GetActor()), *GetNameSafe(Hit.GetComponent()),
				Hit.bBlockingHit ? 1 : 0, Hit.bStartPenetrating ? 1 : 0, Hit.Time, Hit.PenetrationDepth, *Hit.ImpactNormal.ToString());
		}
	}
	if (bLog) UE_LOG(LogTemp, Display, TEXT("SNAKE MOVE TARGET name=%s here=%s target=%s distance=%.3f"),
		*VictimName, *Here.ToString(), *MoveTarget.ToString(), FVector::Dist2D(Here, MoveTarget));
	RetargetTimer = 1.1f;
}

void AVictim::GetBitten()
{
	if (bHeld)
	{
		return;
	}
	bHeld = true;
	NextCry = 2.6f;
	bBitten = true;
	bPanicking = true;
	PanicDelay = 0.65f;
	CurrentSpeed = 0.f;
	bPlayingJog = false;
	if (Shout)
	{
		Shout->SetVisibility(false);
	}
	if (!IsKitchen() || !PlayKitchenCue(this, VictimName))
	{
		USoundWaveProcedural* Yelp = MakeScreamWave(this, FMath::Rand(), true);
		UGameplayStatics::PlaySoundAtLocation(this, Yelp, GetActorLocation(), 1.3f,
			FMath::FRandRange(0.75f, 1.0f));
	}

	// A defensive bite is not an instant kill. Keep the person upright and
	// collidable; after a short reaction pause they retreat more slowly.
	PlayAnim(IdleAnim, true);
	FollowFloorSupport();
	Retarget();
	if (IsKitchen()) StartStumble();
	UE_LOG(LogTemp, Display, TEXT("SNAKE REACTION name=%s bitten=1 alive=1"), *VictimName);
}

void AVictim::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Dress) PriyaDress::Update(Dress, MayaBody);
	if (bHeld && (NextCry -= DeltaSeconds) <= 0.f)
	{
		NextCry = FMath::FRandRange(2.5f,3.4f);
		if (IsKitchen()) PlayKitchenCue(this, TEXT("Alarm"));
		else UGameplayStatics::PlaySound2D(this,MakeScreamWave(this,FMath::Rand(),false),.65f,bFemale ? 1.f : .72f);
	}
	if (Shock > 0.f) { UpdateStumble(DeltaSeconds); return; }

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
			const float Pace = bHeld ? 1.06f + .17f*FMath::Sin(GetWorld()->GetTimeSeconds()*5.f) : (bBitten ? .65f : 1.f);
			CurrentSpeed = FMath::FInterpTo(CurrentSpeed, Speed * Pace, DeltaSeconds, 3.f);
			const FVector Before = GetActorLocation();
			FHitResult Hit;
			AddActorWorldOffset(Dir * CurrentSpeed * DeltaSeconds, true, &Hit);
			FollowFloorSupport();
			const bool bMoving = FVector::DistSquared2D(Before, GetActorLocation()) > FMath::Square(8.f * DeltaSeconds);
			if (bMoving != bPlayingJog)
			{
				bPlayingJog = bMoving;
				PlayAnim(bMoving ? JogAnim : IdleAnim, true);
			}
			USkeletalMeshComponent* AnimatedBody = bMaya ? MayaBody : Skeleton;
			if (AnimatedBody)
			{
				const float ActualSpeed = FVector::Dist2D(Before, GetActorLocation()) / FMath::Max(DeltaSeconds, .001f);
				AnimatedBody->SetPlayRate(bMoving ? FMath::Clamp(ActualSpeed / 190.f, .25f, 1.2f) : 1.f);
			}
			if (Hit.bBlockingHit) RetargetTimer = 0.f;
			if (bMovementDebug && GetWorld()->GetTimeSeconds() >= NextMovementLogTime)
			{
				NextMovementLogTime = GetWorld()->GetTimeSeconds() + .5f;
				UE_LOG(LogTemp, Display, TEXT("SNAKE MOVE STEP name=%s bitten=%d requested=%.3f actual=%.3f location=%s actor=%s comp=%s blocked=%d startPen=%d time=%.4f depth=%.3f normal=%s jog=%d"),
					*VictimName, bBitten ? 1 : 0, CurrentSpeed * DeltaSeconds, FVector::Dist2D(Before, GetActorLocation()),
					*GetActorLocation().ToString(), *GetNameSafe(Hit.GetActor()), *GetNameSafe(Hit.GetComponent()),
					Hit.bBlockingHit ? 1 : 0, Hit.bStartPenetrating ? 1 : 0, Hit.Time, Hit.PenetrationDepth,
					*Hit.ImpactNormal.ToString(), bPlayingJog ? 1 : 0);
			}
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.f, Dir.Rotation().Yaw, 0.f), DeltaSeconds, 7.f));
		}
		else if (bPlayingJog)
		{
			bPlayingJog = false;
			CurrentSpeed = 0.f;
			PlayAnim(IdleAnim, true);
		}

		// Keep the panic inside this room.
		FVector Loc = GetActorLocation();
		Loc.X = FMath::Clamp(Loc.X, RoomCenter.X - 350.f, RoomCenter.X + 350.f);
		Loc.Y = FMath::Clamp(Loc.Y, RoomCenter.Y - 350.f, RoomCenter.Y + 350.f);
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
