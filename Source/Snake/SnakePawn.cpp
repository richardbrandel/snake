#include "SnakePawn.h"
#include "SnakeAnatomy.h"
#include "SnakeWorld.h"
#include "Victim.h"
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
#include "ProceduralMeshComponent.h"

namespace
{
FCollisionObjectQueryParams SnakeSupportObjects()
{
    // These are OBJECT types, not a trace-response channel. World.MakePart's
    // default BlockAllDynamic floors must remain queryable alongside static
    // procedural fixtures; Pawn capsules must never become ground support.
    FCollisionObjectQueryParams Objects;
    Objects.AddObjectTypesToQuery(ECC_WorldStatic);
    Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
    return Objects;
}

bool IsSnakeSupport(const FHitResult& Hit)
{
    return Hit.bBlockingHit && !Hit.bStartPenetrating && Hit.ImpactNormal.Z>=.55f;
}

void LogSnakeSupportHit(const TCHAR* Site,const FHitResult& Hit,float Clearance)
{
    const UPrimitiveComponent* Component=Hit.GetComponent();
    UE_LOG(LogTemp,Display,TEXT("SNAKE SUPPORT HIT site=%s actor=%s component=%s object_type=%d blocking=%d start_penetrating=%d normal_z=%.3f impact=%s clearance=%.3fcm"),
        Site,*GetNameSafe(Hit.GetActor()),*GetNameSafe(Component),Component ? int32(Component->GetCollisionObjectType()) : -1,
        Hit.bBlockingHit,Hit.bStartPenetrating,Hit.ImpactNormal.Z,*Hit.ImpactPoint.ToCompactString(),Clearance);
}

UMaterialInstanceDynamic* SnakeMaterial(UObject* Owner, const FLinearColor& Color)
{
    UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!Base) return nullptr;
    UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, Owner);
    Mat->SetVectorParameterValue(TEXT("Color"), Color);
    return Mat;
}
UProceduralMeshComponent* SnakeSurface(AActor* Owner, USceneComponent* Parent, const FName Name)
{
    UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(Owner, Name);
    Mesh->SetupAttachment(Parent);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCastShadow(true);
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->RegisterComponent();
    return Mesh;
}
// Original closed, low-profile jaw with a dark lip rim. Local hinge is at X=0.
void BuildJaw(UProceduralMeshComponent* Mesh, UMaterialInterface* Belly, UMaterialInterface* Lip)
{
    TArray<FVector> V, N;
    TArray<FVector2D> UV;
    TArray<int32> T[2];
    constexpr int Rows = 25, Sides = 32;
    for (int I=0; I<Rows; ++I)
    {
        const float U = float(I)/(Rows-1);
        const float Width = FMath::Max(.015f, 2.6f * FMath::Pow(FMath::Max(0.f,FMath::Sin(U*PI)), .45f));
        for (int J=0; J<=Sides; ++J)
        {
            const float A = 2.f*PI*J/Sides;
            V.Add(FVector(U*8.1f, Width*FMath::Cos(A), -.55f + .66f*FMath::Sin(A)));
            N.Add(FVector(0.f, FMath::Cos(A)*.35f, FMath::Sin(A)).GetSafeNormal());
            UV.Add(FVector2D(U, float(J)/Sides));
            if (I<Rows-1 && J<Sides)
            {
                const int K=I*(Sides+1)+J;
                T[J<Sides/2 ? 1 : 0].Append({K,K+1,K+Sides+1,K+1,K+Sides+2,K+Sides+1});
            }
        }
    }
    const int Cap=V.Num();
    V.Add(FVector(0,0,-.55f)); V.Add(FVector(8.1f,0,-.55f));
    N.Add(-FVector::ForwardVector); N.Add(FVector::ForwardVector);
    UV.Add(FVector2D(0,.5)); UV.Add(FVector2D(1,.5));
    for (int J=0; J<Sides; ++J)
    {
        T[0].Append({Cap,J+1,J});
        const int K=(Rows-1)*(Sides+1)+J;
        T[0].Append({Cap+1,K,K+1});
    }
    for (int M=0; M<2; ++M)
    {
        // UE clockwise fronts: analytical normals above already point outward.
        for (int I=0; I<T[M].Num(); I+=3) Swap(T[M][I+1],T[M][I+2]);
        Mesh->CreateMeshSection_LinearColor(M,V,T[M],N,UV,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false);
        Mesh->SetMaterial(M,M==0 ? Belly : Lip);
    }
}
}

ASnakePawn::ASnakePawn()
{
    PrimaryActorTick.bCanEverTick = true;
    HeadCollision = CreateDefaultSubobject<USphereComponent>(TEXT("HeadCollision"));
    HeadCollision->InitSphereRadius(3.8f);
    HeadCollision->SetCollisionProfileName(TEXT("Pawn"));
    HeadCollision->SetGenerateOverlapEvents(true);
    RootComponent = HeadCollision;
    FloatingMovement = CreateDefaultSubobject<UFloatingPawnMovement>(TEXT("FloatingMovement"));
    FloatingMovement->MaxSpeed = 110.f;
    FloatingMovement->Acceleration = 260.f;
    FloatingMovement->Deceleration = 380.f;
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 150.f;
    // Orbit around a raised pivot, not a floor-level pivot with a rotating
    // offset. The entire camera sweep now starts above the wet channel.
    CameraBoom->TargetOffset = FVector(0.f,0.f,52.f);
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 14.f;
    CameraBoom->bDoCollisionTest = true;
    CameraBoom->ProbeSize = 16.f;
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
    SnakeRT->InitAutoFormat(640,720);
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
    // At a snake's eye height the engine's default 10 cm near plane clips
    // the floor out of the lower half of the view. Use a centimetre-scale plane.
    SnakeCapture->bOverride_CustomNearClippingPlane = true;
    SnakeCapture->CustomNearClippingPlane = 0.5f;
    // Spawn placement belongs to GameMode/the fixture harness. BeginPlay can run
    // after GameMode's placement, so overriding Z here creates a false 140 cm
    // descent which must never become the animal's travelled spine.
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        FRotator Rot = PC->GetControlRotation();
        Rot.Pitch = -8.f; Rot.Yaw = 0.f;
        PC->SetControlRotation(Rot);
    }
}

UStaticMeshComponent* ASnakePawn::MakePart(UStaticMesh* Mesh, const FVector& Location,
    const FRotator& Rotation, const FVector& Scale, const FLinearColor& Color)
{
    if (!Mesh) return nullptr;
    UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
    Part->SetupAttachment(RootComponent);
    Part->SetStaticMesh(Mesh);
    Part->SetRelativeLocation(Location-FVector(0,0,1.9f));
    Part->SetRelativeRotation(Rotation);
    Part->SetRelativeScale3D(Scale);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCastShadow(true);
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetMaterial(0, SnakeMaterial(this,Color));
    Part->RegisterComponent();
    return Part;
}

void ASnakePawn::BuildBody()
{
    // Muted olive / umber saddles with a pale ventral surface. Geometry, not a
    // chain of spheres, supplies the silhouette and the small scale relief.
    SkinMaterials.Add(SnakeMaterial(this,FLinearColor(.16f,.185f,.085f)));
    SkinMaterials.Add(SnakeMaterial(this,FLinearColor(.052f,.057f,.025f)));
    SkinMaterials.Add(SnakeMaterial(this,FLinearColor(.40f,.355f,.205f)));
    SkinMaterials.Add(SnakeMaterial(this,FLinearColor(.018f,.012f,.009f)));
    SkinMesh = SnakeSurface(this,RootComponent,TEXT("ContinuousSkin"));
    SkinMesh->SetAbsolute(true,true,true);
    SkinMesh->SetWorldTransform(FTransform::Identity);
    // This built-in material is MSM_DefaultLit and consumes vertex colour as
    // diffuse pigment. Unlike section colours it interpolates saddle edges.
    UMaterialInterface* VertexSkin=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/EngineDebugMaterials/VertexColorMaterial.VertexColorMaterial"));
    ensureMsgf(VertexSkin,TEXT("SNAKE vertex-colour skin material missing"));
    for (int M=0; M<3; ++M) SkinMesh->SetMaterial(M,VertexSkin ? VertexSkin : SkinMaterials[M]);
    JawMesh = SnakeSurface(this,RootComponent,TEXT("ArticulatedJaw"));
    JawMesh->SetRelativeLocation(FVector(-3.f,0.f,-2.45f));
    BuildJaw(JawMesh,SkinMaterials[2],SkinMaterials[3]);
    TongueMesh = SnakeSurface(this,RootComponent,TEXT("ForkedTongue"));
    TongueMesh->SetRelativeLocation(FVector(0,0,-1.9f));
    TongueMesh->SetMaterial(0,SnakeMaterial(this,FLinearColor(.11f,.014f,.023f)));

    UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    // Small lateral eyes, embedded in the cheek, no eyebrows or human grin.
    for (int Side : {-1,1})
    {
        // The iris is a shallow lateral lens almost flush with the cheek, not
        // a whole golden sphere sitting on top of it. Narrow dark socket margin.
        MakePart(Sphere,FVector(.1f,Side*3.015f,.65f),FRotator::ZeroRotator,
            FVector(.010f,.002f,.010f),FLinearColor(.045f,.038f,.022f));
        UStaticMeshComponent* Eye = MakePart(Sphere,FVector(.1f,Side*3.025f,.65f),FRotator::ZeroRotator,
            FVector(.007f,.003f,.008f),FLinearColor(.13f,.105f,.048f));
        if (Side<0) LeftEye=Eye; else RightEye=Eye;
        MakePart(Sphere,FVector(.13f,Side*3.175f,.65f),FRotator::ZeroRotator,
            FVector(.0018f,.0007f,.0055f),FLinearColor(.004f,.004f,.003f));
        MakePart(Sphere,FVector(3.15f,Side*1.63f,1.03f),FRotator::ZeroRotator,
            FVector(.0035f,.0025f,.0025f),FLinearColor(.012f,.01f,.007f));
    }
    SnakeAnatomy::Triangles([this](int M,int A,int B,int C) { SkinTriangles[M].Append({A,B,C}); });
    UE_LOG(LogTemp,Display,TEXT("SNAKE ANATOMY length=100.0cm max_diameter=7.6cm rings=%d sides=%d closed_caps=2 surface=continuous"),
        SnakeAnatomy::Rings,SnakeAnatomy::Sides);
}

void ASnakePawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    BiteCooldown=FMath::Max(0.f,BiteCooldown-DeltaSeconds);
    BiteAnimTime=FMath::Max(0.f,BiteAnimTime-DeltaSeconds);
    if (IsHolding())
    {
        if (Held.IsValid() && HoldRemaining()>0.f) { FollowBite(); return; }
        ReleaseBite();
    }
    if (bEmerging)
    {
        EmergeTime+=DeltaSeconds;
        const float Alpha=FMath::Clamp(EmergeTime/EmergeDuration,0.f,1.f);
        const float Distance=EmergeRouteLengths.Last()*Alpha*Alpha*(3.f-2.f*Alpha);
        TravelDistance+=Distance-EmergeRouteDistance;
        EmergeRouteDistance=Distance;
        SetActorLocation(SampleEmergenceRoute(Distance));
        const FVector Tangent=(SampleEmergenceRoute(Distance+.5f)-SampleEmergenceRoute(Distance-.5f)).GetSafeNormal();
        if (!Tangent.IsNearlyZero())
        {
            FRotator Facing=Tangent.Rotation();
            if (Tangent.SizeSquared2D()<.0001f) Facing.Yaw=GetActorRotation().Yaw;
            SetActorRotation(Facing);
        }
        // Reconstruct history along the actual curve, not the chord between
        // frames. Even a slow frame must not send the body through the rim.
        Trail.Reset(220);
        for (int I=0; I<220; ++I) Trail.Add(SampleEmergenceRoute(Distance-I*TrailSpacing));
        bBodyInitialized=true;
        UpdateBody(DeltaSeconds);
        UpdateFace();
        if (SnakeCapture)
        {
            const FRotator View=Controller ? Controller->GetControlRotation() : GetActorRotation();
            SnakeCapture->SetWorldLocation(GetActorLocation()+FVector(0,0,2)+View.Vector()*6.f);
            SnakeCapture->SetWorldRotation(View);
        }
        if (Alpha>=1.f)
        {
            bEmerging=false;
            SetActorEnableCollision(true);
            ConsumeMovementInputVector();
            FloatingMovement->Activate();
            UE_LOG(LogTemp,Display,TEXT("SNAKE EMERGENCE complete duration=%.2fs path=%.2fcm head=%s tail=%s"),
                EmergeDuration,EmergeRouteLengths.Last(),*GetActorLocation().ToCompactString(),*Spine.Last().ToCompactString());
            NextBodyWarn=0.f;
        }
        return;
    }
    if (ForwardInput*ForwardInput+RightInput*RightInput>.01f && Controller)
    {
        const FRotator YawOnly(0.f,Controller->GetControlRotation().Yaw,0.f);
        FVector Dir=FRotationMatrix(YawOnly).GetUnitAxis(EAxis::X)*ForwardInput
            + FRotationMatrix(YawOnly).GetUnitAxis(EAxis::Y)*RightInput;
        Dir.Z=0.f; Dir.Normalize();
        // A small distance-driven steering wave is laid into the actual travelled
        // trail, so the body follows the bend instead of waving sideways in place.
        const float Wave=FMath::Sin(TravelDistance*.105f)*8.f;
        const FRotator Target(0.f,Dir.Rotation().Yaw+Wave,0.f);
        SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(),Target,DeltaSeconds,115.f));
        AddMovementInput(GetActorForwardVector(),1.f);
    }
    SnapToGround();
    if (APlayerController* PC=Cast<APlayerController>(GetController()))
    {
        FRotator Rot=PC->GetControlRotation();
        // Keep a usable chase distance at the upper stop; the separate
        // in-room eye camera has no trailing arm and can look higher.
        Rot.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Rot.Pitch),-65.f,bEmerged ? 55.f : 14.f);
        PC->SetControlRotation(Rot);
    }
    if (bEmerged && SnakeCapture)
    {
        const FRotator View=Controller ? Controller->GetControlRotation() : GetActorRotation();
        SnakeCapture->SetWorldLocation(GetActorLocation()+FVector(0.f,0.f,2.f)+View.Vector()*6.f);
        SnakeCapture->SetWorldRotation(View);
    }
    UpdateBody(DeltaSeconds);
    UpdateFace();
}

void ASnakePawn::SnapToGround()
{
    const FVector Loc=GetActorLocation();
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(SnakeGround),false,this);
    const bool bHit=GetWorld()->LineTraceSingleByObjectType(Hit,Loc+FVector(0,0,6),Loc-FVector(0,0,600),SnakeSupportObjects(),Params);
    if (bHit && IsSnakeSupport(Hit))
    {
        const float TargetZ=Hit.ImpactPoint.Z+3.95f;
        const float Z=FMath::FInterpTo(Loc.Z,TargetZ,FMath::Min(.05f,GetWorld()->GetDeltaSeconds()),12.f);
        SetActorLocation(FVector(Loc.X,Loc.Y,Z));
        // Ground correction is not locomotion. Translate existing history by
        // exactly the same correction before recording any head displacement.
        // Otherwise a stationary spawn settling from above fills the entire
        // 1 m trail with vertical samples and draws an upright pole.
        const double GroundCorrection=Z-Loc.Z;
        for (FVector& Point : Trail) Point.Z+=GroundCorrection;
    }
    else if (bHit && GetWorld()->GetTimeSeconds()>NextBodyWarn)
    {
        // Shares the body diagnostic timer; at most one head rejection per
        // interval, never one message per render frame.
        LogSnakeSupportHit(TEXT("head_rejected"),Hit,Loc.Z-Hit.ImpactPoint.Z-3.95f);
    }
}

FVector ASnakePawn::SampleTrail(float Distance) const
{
    if (Trail.IsEmpty()) return GetActorLocation()-GetActorForwardVector()*Distance;
    FVector Prev=GetActorLocation();
    for (const FVector& Point : Trail)
    {
        const float Span=FVector::Distance(Prev,Point);
        if (Span>UE_SMALL_NUMBER && Distance<=Span) return FMath::Lerp(Prev,Point,Distance/Span);
        Distance-=Span;
        Prev=Point;
    }
    return Prev-GetActorForwardVector()*FMath::Max(0.f,Distance);
}

void ASnakePawn::UpdateBody(float DeltaSeconds)
{
    const FVector Head=GetActorLocation(), Forward=GetActorForwardVector();
    if (!bBodyInitialized || (!Trail.IsEmpty() && FVector::Distance(Head,Trail[0])>60.f))
    {
        Trail.Reset();
        // Seed a relaxed, shallow S rather than a ruler-straight tail. During
        // emergence the history leads into the pipe instead of lying across it.
        for (int I=0; I<180; ++I)
        {
            const float D=I*TrailSpacing;
            const FVector Back=bEmerging && !EmergeEnd.Equals(EmergeStart) ? -(EmergeEnd-EmergeStart).GetSafeNormal() : -Forward;
            Trail.Add(Head+Back*D+(bEmerging ? FVector::ZeroVector : GetActorRightVector()*FMath::Sin(D*.075f)*3.f));
        }
        bBodyInitialized=true;
    }
    const FVector Previous=Trail[0];
    const float Moved=FVector::Distance(Head,Previous);
    if (Moved>=TrailSpacing)
    {
        const int Count=FMath::FloorToInt(Moved/TrailSpacing);
        const FVector Direction=(Head-Previous).GetSafeNormal();
        for (int I=1; I<=Count; ++I) Trail.Insert(Previous+Direction*(I*TrailSpacing),0);
        TravelDistance+=Count*TrailSpacing;
        if (Trail.Num()>220) Trail.SetNum(220,EAllowShrinking::No);
    }
    Spine.SetNum(SnakeAnatomy::Rings);
    float MinClearance=1000.f,MaxClearance=-1000.f;
    int SupportedRings=0,UnsupportedRings=0;
    int RejectedSupportHits=0;
    FHitResult MinSupportHit,MaxSupportHit,RejectedSupportHit;
    const FCollisionObjectQueryParams SupportObjects=SnakeSupportObjects();
    for (int I=0; I<Spine.Num(); ++I)
    {
        const float D=float(I)*SnakeAnatomy::Length/(Spine.Num()-1);
        const FVector Rigid=Head+Forward*(5.f-D)-GetActorUpVector()*1.9f;
        const float NeckBlend=SnakeAnatomy::Smooth((D-8.f)/10.f);
        FVector Pos=FMath::Lerp(Rigid,SampleTrail(FMath::Max(0.f,D-5.f)),NeckBlend);
        if (bEmerging && bFixtureEmergence && D>=10.f)
        {
            // Once outside the fixture, gradually bring the underside onto the
            // floor as the descent flattens. This is an anatomical centre-height
            // offset, not a teleport or a trace through the bowl/pipe.
            const float Outside=SnakeAnatomy::Smooth((Pos.Y-EmergeFrontY)/6.f);
            const float NearFloor=SnakeAnatomy::Smooth((EmergeFloorZ+14.f-Pos.Z)/10.f);
            const float NeckContact=SnakeAnatomy::Smooth((D-8.f)/8.f);
            Pos.Z-=(3.95f-SnakeAnatomy::FloorOffset(D)-.12f)*Outside*NearFloor*NeckContact;
        }
        if (!bEmerging && D>=10.f)
        {
            FHitResult Hit;
            FCollisionQueryParams Params(SCENE_QUERY_STAT(SnakeBodyGround),false,this);
            // Trace from the current support height, not the ceiling: avoids
            // snapping a floor snake onto the top of a sink or counter.
            const bool bHit=GetWorld()->LineTraceSingleByObjectType(Hit,Pos+FVector(0,0,5),Pos-FVector(0,0,600),SupportObjects,Params);
            const bool bSupported=bHit && IsSnakeSupport(Hit);
            if (bHit && !bSupported)
            {
                ++RejectedSupportHits;
                RejectedSupportHit=Hit;
            }
            if (bSupported)
            {
                const float Support=Hit.ImpactPoint.Z+SnakeAnatomy::FloorOffset(D)+.12f;
                const float ContactBlend=SnakeAnatomy::Smooth((D-8.f)/8.f);
                Pos.Z=FMath::Lerp(float(Rigid.Z),Support,ContactBlend);
            }
            // Apply continuity on BOTH hit and miss. Previously the first miss
            // after a supported ring could jump ~80 cm back into old history.
            if (I>0) Pos.Z=FMath::Clamp(Pos.Z,Spine[I-1].Z-.24,Spine[I-1].Z+.24);
            if (D>=18.f && bSupported)
            {
                const float Clearance=Pos.Z-SnakeAnatomy::FloorOffset(D)-Hit.ImpactPoint.Z;
                if (Clearance<MinClearance) { MinClearance=Clearance; MinSupportHit=Hit; }
                if (Clearance>MaxClearance) { MaxClearance=Clearance; MaxSupportHit=Hit; }
                ++SupportedRings;
            }
            else if (D>=18.f) ++UnsupportedRings;
        }
        Spine[I]=Pos;
    }
    UpdateSkin();
    if (GetWorld()->GetTimeSeconds()>NextBodyWarn)
    {
        NextBodyWarn=GetWorld()->GetTimeSeconds()+(bEmerging ? 1.f : 5.f);
        float Length=0.f,MaxStep=0.f;
        bool bFinite=true;
        for (int I=1; I<Spine.Num(); ++I)
        {
            const float Step=FVector::Distance(Spine[I-1],Spine[I]);
            Length+=Step; MaxStep=FMath::Max(MaxStep,Step);
            bFinite &= !Spine[I].ContainsNaN();
        }
        UE_LOG(LogTemp,Display,TEXT("SNAKE SPINE measured_length=%.2fcm max_ring_step=%.3fcm finite=%d emerging=%d trail_samples=%d head=%s tail=%s"),
            Length,MaxStep,bFinite,bEmerging,Trail.Num(),*Head.ToCompactString(),*Spine.Last().ToCompactString());
        if (SupportedRings>0)
            UE_LOG(LogTemp,Display,TEXT("SNAKE CONTACT supported_rings=%d unsupported_rings=%d min_clearance=%.3fcm max_clearance=%.3fcm target=0.12cm"),
                SupportedRings,UnsupportedRings,MinClearance,MaxClearance);
        if (!bFinite || MaxStep>3.f)
            UE_LOG(LogTemp,Warning,TEXT("SNAKE INVARIANT body discontinuity: expected<=3.0cm actual=%.3fcm"),MaxStep);
        if (!bEmerging && SupportedRings>0 && (MinClearance<-.3f || MaxClearance>2.f))
        {
            UE_LOG(LogTemp,Warning,TEXT("SNAKE INVARIANT body support: min=%.3fcm max=%.3fcm (ledge/obstacle requires review)"),MinClearance,MaxClearance);
            LogSnakeSupportHit(TEXT("body_min"),MinSupportHit,MinClearance);
            LogSnakeSupportHit(TEXT("body_max"),MaxSupportHit,MaxClearance);
        }
        if (RejectedSupportHits>0)
        {
            UE_LOG(LogTemp,Display,TEXT("SNAKE SUPPORT rejected_rings=%d (penetrating/non-upward hits are not support)"),RejectedSupportHits);
            LogSnakeSupportHit(TEXT("body_rejected"),RejectedSupportHit,0.f);
        }
    }
}

void ASnakePawn::UpdateSkin()
{
    const int Stride=SnakeAnatomy::Sides+1, Count=SnakeAnatomy::Rings*Stride;
    SkinVertices.SetNum(Count+2); SkinNormals.SetNum(Count+2); SkinUV.SetNum(Count+2);
    const bool bBuildColors=SkinColors.Num()!=Count+2;
    if (bBuildColors) SkinColors.SetNum(Count+2);
    for (int I=0; I<SnakeAnatomy::Rings; ++I)
    {
        const float D=float(I)*SnakeAnatomy::Length/(SnakeAnatomy::Rings-1);
        const FVector Tangent=(Spine[FMath::Max(0,I-1)]-Spine[FMath::Min(I+1,Spine.Num()-1)]).GetSafeNormal();
        FVector Side=FVector::CrossProduct(FVector::UpVector,Tangent).GetSafeNormal();
        if (Side.IsNearlyZero()) Side=GetActorRightVector();
        const FVector Up=FVector::CrossProduct(Tangent,Side).GetSafeNormal();
        for (int J=0; J<Stride; ++J)
        {
            const float A=J==SnakeAnatomy::Sides ? 0.f : 2.f*PI*J/SnakeAnatomy::Sides;
            const float Relief=SnakeAnatomy::Relief(D,A);
            const float Radius=SnakeAnatomy::SurfaceRadius(D,A);
            float Z=SnakeAnatomy::Vertical(D,A);
            if (D<12.f) Z=FMath::Lerp(FMath::Max(Z,-.48f),Z,float(SnakeAnatomy::Smooth((D-8.f)/4.f)));
            const float VentralGroove=FMath::Sin(A)<-.48f ? .035f*FMath::Pow(FMath::Sin(D*PI/.95f),8.f) : 0.f;
            SkinVertices[I*Stride+J]=Spine[I]+Side*(Radius*FMath::Cos(A))
                + Up*(Z+Relief*FMath::Sin(A)+VentralGroove);
            SkinUV[I*Stride+J]=FVector2D(D/100.f,float(J)/SnakeAnatomy::Sides);
            if (bBuildColors)
            {
                const SnakeAnatomy::FColor C=SnakeAnatomy::SkinColor(D,A);
                SkinColors[I*Stride+J]=FLinearColor(C.R,C.G,C.B,1.f);
            }
        }
    }
    // Surface-derived normals include taper and physical scale relief.
    for (int I=0; I<SnakeAnatomy::Rings; ++I)
        for (int J=0; J<Stride; ++J)
        {
            const int Prev=(J+SnakeAnatomy::Sides-1)%SnakeAnatomy::Sides;
            const int Next=(J+1)%SnakeAnatomy::Sides;
            const FVector Along=SkinVertices[FMath::Min(I+1,SnakeAnatomy::Rings-1)*Stride+J]
                -SkinVertices[FMath::Max(I-1,0)*Stride+J];
            const FVector Around=SkinVertices[I*Stride+Next]-SkinVertices[I*Stride+Prev];
            SkinNormals[I*Stride+J]=FVector::CrossProduct(Along,Around).GetSafeNormal();
        }
    SkinVertices[Count]=Spine[0]; SkinVertices[Count+1]=Spine.Last();
    SkinNormals[Count]=GetActorForwardVector();
    SkinNormals[Count+1]=(Spine.Last()-Spine[Spine.Num()-2]).GetSafeNormal();
    SkinUV[Count]=FVector2D(0,.5); SkinUV[Count+1]=FVector2D(1,.5);
    SkinColors[Count]=SkinColors[0]; SkinColors[Count+1]=SkinColors[Count-1];
    for (int M=0; M<3; ++M)
    {
        if (!bSkinCreated)
            SkinMesh->CreateMeshSection_LinearColor(M,SkinVertices,SkinTriangles[M],SkinNormals,SkinUV,SkinColors,TArray<FProcMeshTangent>(),false,false);
        else
            SkinMesh->UpdateMeshSection_LinearColor(M,SkinVertices,SkinNormals,SkinUV,SkinColors,TArray<FProcMeshTangent>(),false);
    }
    bSkinCreated=true;
}

void ASnakePawn::UpdateFace()
{
    const float Open=BiteAnimTime>0.f ? FMath::Sin((1.f-BiteAnimTime/.22f)*PI) : (IsHolding() ? .32f : 0.f);
    JawMesh->SetRelativeRotation(FRotator(-Open*32.f,0,0));
    const float Phase=FMath::Fmod(GetWorld()->GetTimeSeconds(),3.7f);
    const float Extension=(Phase<.48f && Open<.01f) ? FMath::Sin(Phase/.48f*PI) : 0.f;
    TongueMesh->SetVisibility(Extension>.03f);
    if (Extension<=.03f) return;
    const float Tip=5.f+Extension*5.5f;
    const float Z=-.55f+FMath::Sin(Phase*65.f)*.12f;
    TArray<FVector> V={FVector(4.8f,-.12f,-.6f),FVector(Tip-1.3f,-.09f,Z),FVector(Tip,-.65f,Z),
        FVector(Tip-1.1f,0.f,Z),FVector(Tip,.65f,Z),FVector(Tip-1.3f,.09f,Z),FVector(4.8f,.12f,-.6f)};
    TArray<int32> T={0,1,5,0,5,6,1,2,3,3,4,5,1,3,5,5,1,0,6,5,0,3,2,1,5,4,3,5,3,1};
    TArray<FVector> N; N.Init(FVector::UpVector,V.Num());
    TongueMesh->CreateMeshSection_LinearColor(0,V,T,N,TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false);
}

void ASnakePawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    PlayerInputComponent->BindAxis("MoveForward",this,&ASnakePawn::MoveForward);
    PlayerInputComponent->BindAxis("MoveRight",this,&ASnakePawn::MoveRight);
    PlayerInputComponent->BindAxis("Turn",this,&ASnakePawn::Turn);
    PlayerInputComponent->BindAxis("LookUp",this,&ASnakePawn::LookUp);
    PlayerInputComponent->BindAction("Bite",IE_Pressed,this,&ASnakePawn::Bite);
    PlayerInputComponent->BindAction("SlipAway",IE_Pressed,this,&ASnakePawn::SlipAway);
}
void ASnakePawn::MoveForward(float Value) { ForwardInput=Value; }
void ASnakePawn::MoveRight(float Value) { RightInput=Value; }
void ASnakePawn::Turn(float Value) { AddControllerYawInput(Value*1.35f); }
void ASnakePawn::LookUp(float Value) { AddControllerPitchInput(Value*1.1f); }
FVector2D ASnakePawn::StrikePoint(const FVector& Point) const
{
    if (!SnakeCapture) return FVector2D(.5,.5);
    const FVector Local=SnakeCapture->GetComponentTransform().InverseTransformPosition(Point);
    const double Width=2.*FMath::Max(Local.X,1.)*FMath::Tan(FMath::DegreesToRadians(SnakeCapture->FOVAngle*.5));
    return FVector2D(FMath::Clamp(.5+Local.Y/Width,.06,.94),
        FMath::Clamp(.5-Local.Z/Width*SnakeRT->SizeX/SnakeRT->SizeY,.14,.82));
}
void ASnakePawn::Bite()
{
    if (!BiteReady()) return;
    BiteCooldown=.55f; BiteAnimTime=.22f;
    FString Line; bool bHit=false;
    TActorIterator<ASnakeWorld> It(GetWorld());
    if (It) bHit=(*It)->TryBite(GetActorLocation(),BiteAim(),Line);
    if (bHit)
    {
        ++BiteCount; BiteMessage=Line;
        BiteMessageUntil=GetWorld()->GetTimeSeconds()+3.5f;
        ShowMessage(Line,3.5f);
    }
    else ShowMessage(TEXT("You bite the air. It does not scream."),1.2f);
}
void ASnakePawn::SlipAway()
{
    TActorIterator<ASnakeWorld> It(GetWorld());
    if (It) (*It)->RequestSlipAway();
}
void ASnakePawn::ShowMessage(const FString& Message,float Seconds)
{
    StatusMessage=Message;
    StatusMessageUntil=GetWorld() ? GetWorld()->GetTimeSeconds()+Seconds : Seconds;
}
FString ASnakePawn::GetStatusMessage() const
{
    return (!GetWorld() || GetWorld()->GetTimeSeconds()>StatusMessageUntil) ? FString() : StatusMessage;
}
FString ASnakePawn::GetBiteMessage() const
{
    return (!GetWorld() || GetWorld()->GetTimeSeconds()>BiteMessageUntil) ? FString() : BiteMessage;
}
void ASnakePawn::SetEmerged(bool bNewEmerged)
{
    bEmerged=bNewEmerged;
    if (SnakeCapture) SnakeCapture->bCaptureEveryFrame=bEmerged;
}
void ASnakePawn::BeginEmergence(const FVector& HeadStart,const FVector& HeadEnd)
{
    bFixtureEmergence=false;
    EmergeRoute={HeadStart,HeadEnd};
    StartEmergenceRoute(1.4f);
}

FVector ASnakePawn::SampleEmergenceRoute(float Distance) const
{
    if (EmergeRoute.Num()<2) return GetActorLocation();
    if (Distance<0.f)
        return EmergeRoute[0]+(EmergeRoute[1]-EmergeRoute[0]).GetSafeNormal()*Distance;
    for (int I=1; I<EmergeRoute.Num(); ++I)
        if (Distance<=EmergeRouteLengths[I])
            return FMath::Lerp(EmergeRoute[I-1],EmergeRoute[I],
                (Distance-EmergeRouteLengths[I-1])/FMath::Max(.001f,EmergeRouteLengths[I]-EmergeRouteLengths[I-1]));
    return EmergeRoute.Last()+(EmergeRoute.Last()-EmergeRoute[EmergeRoute.Num()-2]).GetSafeNormal()
        *(Distance-EmergeRouteLengths.Last());
}

void ASnakePawn::StartEmergenceRoute(float Duration)
{
    EmergeRouteLengths.Reset();
    EmergeRouteLengths.Add(0.f);
    for (int I=1; I<EmergeRoute.Num(); ++I)
        EmergeRouteLengths.Add(EmergeRouteLengths.Last()+FVector::Distance(EmergeRoute[I-1],EmergeRoute[I]));
    EmergeStart=EmergeRoute[0]; EmergeEnd=EmergeRoute.Last();
    EmergeTime=0.f; EmergeRouteDistance=0.f; EmergeDuration=Duration;
    bEmerging=true; NextBodyWarn=0.f;
    FloatingMovement->StopMovementImmediately();
    FloatingMovement->Deactivate();
    ConsumeMovementInputVector();
    SetEmerged(true); SetActorLocation(EmergeStart);
    FRotator Facing=(EmergeRoute[1]-EmergeRoute[0]).Rotation();
    Facing.Yaw=(EmergeEnd-EmergeStart).Rotation().Yaw;
    SetActorRotation(Facing);
    SetActorEnableCollision(false); ResetBody();
    UE_LOG(LogTemp,Display,TEXT("SNAKE EMERGENCE route points=%d length=%.2fcm duration=%.2fs start=%s finish=%s"),
        EmergeRoute.Num(),EmergeRouteLengths.Last(),Duration,*EmergeStart.ToCompactString(),*EmergeEnd.ToCompactString());
}

void ASnakePawn::BeginFixtureEmergence(const FVector& Opening,float FloorZ,float FrontExtent,bool bRaised)
{
    bFixtureEmergence=true;
    EmergeFloorZ=FloorZ;
    EmergeRoute.Reset();
    const float RimZ=bRaised ? Opening.Z : FloorZ;
    const float TurnRadius=bRaised ? 12.f : 6.f;
    const float RiseZ=bRaised ? RimZ+5.f : FloorZ+3.95f;
    const float StartZ=bRaised ? FMath::Max(FloorZ-15.f,RimZ-50.f) : FloorZ-20.f;
    EmergeRoute.Add(FVector(Opening.X,Opening.Y,StartZ));
    auto LineTo=[this](const FVector& End)
    {
        const FVector Start=EmergeRoute.Last();
        const int Steps=FMath::Max(1,FMath::CeilToInt(FVector::Distance(Start,End)/2.f));
        for (int I=1; I<=Steps; ++I) EmergeRoute.Add(FMath::Lerp(Start,End,float(I)/Steps));
    };
    LineTo(FVector(Opening.X,Opening.Y,RiseZ));
    // Quarter circle: vertical at the bore, horizontal above the rim. The
    // entire 7.6cm body envelope clears the lip before any descent begins.
    for (int I=1; I<=24; ++I)
    {
        const float A=(PI*.5f)*I/24.f;
        EmergeRoute.Add(FVector(Opening.X,Opening.Y+TurnRadius*(1.f-FMath::Cos(A)),RiseZ+TurnRadius*FMath::Sin(A)));
    }
    EmergeFrontY=Opening.Y+(bRaised ? FrontExtent+8.f : TurnRadius);
    LineTo(FVector(Opening.X,EmergeFrontY,RiseZ+TurnRadius));
    const FVector P0=EmergeRoute.Last();
    const float Run=bRaised ? FMath::Max(40.f,(RimZ-FloorZ)*.7f) : 14.f;
    const FVector P3(Opening.X,EmergeFrontY+Run,FloorZ+3.95f);
    const FVector P1=P0+FVector(0,Run*.35f,0);
    const FVector P2=P3-FVector(0,Run*.35f,0);
    for (int I=1; I<=80; ++I)
    {
        const float T=float(I)/80.f,U=1.f-T;
        EmergeRoute.Add(P0*(U*U*U)+P1*(3.f*U*U*T)+P2*(3.f*U*T*T)+P3*(T*T*T));
    }
    LineTo(P3+FVector(0,bRaised ? 110.f : 95.f,0));
    StartEmergenceRoute(bRaised ? 4.f : 3.f);
}
void ASnakePawn::EndEmergence()
{
    bEmerging=false; SetEmerged(false); SetActorEnableCollision(true);
    FloatingMovement->Activate();
}
void ASnakePawn::ResetBody()
{
    bBodyInitialized=false;
    // Do not interpolate the camera through solid geometry after teleporting.
    CameraBoom->PreviousArmOrigin = CameraBoom->PreviousDesiredLoc = GetActorLocation() + CameraBoom->TargetOffset;
}
