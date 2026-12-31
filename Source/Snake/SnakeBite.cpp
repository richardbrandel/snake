#include "SnakePawn.h"
#include "SnakeAnatomy.h"
#include "Victim.h"
#include "PriyaDress.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/Controller.h"
#include "Engine/World.h"

FVector AVictim::BiteOutside() const
{
    if (BitePart==TEXT("nose")) return GetActorForwardVector();
    if (BitePart==TEXT("ass")) return -GetActorForwardVector();
    return GetActorRightVector();
}

FVector AVictim::BitePoint() const
{
    const FVector Side=BiteOutside();
    if (BitePart==TEXT("nose")) return EyeCentre()+Side*3.-FVector(0,0,4);
    if (BitePart==TEXT("ear")) return EyeCentre()+Side*7.-GetActorForwardVector()*9.;
    if (!MayaBody) return GetActorLocation()+Side*14.;
    auto Bone=[this](FName Name){ return MayaBody->GetSocketLocation(Name); };
    if (BitePart==TEXT("ass")) return Bone(TEXT("pelvis"))+Side*14.;
    if (BitePart==TEXT("hand")) return Bone(TEXT("hand_r"))+Side*3.;
    if (Dress && BitePart==TEXT("ankle")) return PriyaDress::RightHem(Dress);
    const FVector Foot=Bone(TEXT("foot_r"));
    if (BitePart==TEXT("toe")) return Bone(TEXT("ball_r"))+Side*5.+FVector(0,0,3);
    const bool Calf=BitePart==TEXT("calf");
    return FMath::Lerp(Foot,Bone(TEXT("calf_r")),Calf ? .55 : .13)+Side*(Calf ? 7. : 5.);
}

AVictim* ASnakePawn::HeldPerson() const { return Held.Get(); }
float ASnakePawn::HoldRemaining() const { return FMath::Max(0.,HoldEnd-GetWorld()->GetTimeSeconds()); }

void ASnakePawn::Latch(AVictim* Person)
{
    PreBite=GetActorLocation();
    Held=Person;
    HoldEnd=GetWorld()->GetTimeSeconds()+10.;
    FloatingMovement->StopMovementImmediately();
    FloatingMovement->Deactivate();
    ConsumeMovementInputVector();
    SetActorEnableCollision(false);
    // Sample the animated limb after normal movement, not before the victim runs.
    SetTickGroup(TG_PostPhysics);
    BiteCamera=FVector::ZeroVector;
    FollowBite();
    UE_LOG(LogTemp,Display,TEXT("SNAKE HOLD start=%s part=%s time=%.3f"),*Person->GetVictimName(),*Person->GetBitePart(),GetWorld()->GetTimeSeconds());
}

void ASnakePawn::FollowBite()
{
    AVictim* V=Held.Get();
    const FVector Point=V->BitePoint(), Out=V->BiteOutside(), Up=FVector::UpVector;
    const FVector Across=FVector::CrossProduct(Up,Out);
    const double Floor=V->GetActorLocation().Z-88.;
    const double Time=GetWorld()->GetTimeSeconds();
    SetActorLocationAndRotation(Point+Out*4.5+Up*1.9,(-Out).Rotation());
    // Rebuild an arc-length sampled body from the grip. Let high bites hang
    // under gravity, and sweep the free tail over the floor for low bites.
    Spine.SetNum(SnakeAnatomy::Rings);
    constexpr double Step=double(SnakeAnatomy::Length)/(SnakeAnatomy::Rings-1);
    Spine[0]=Point-Out*.5;
    for (int I=1;I<Spine.Num();++I)
    {
        const double D=I*Step, Flex=FMath::SmoothStep(9.,36.,D);
        const double Sway=.67*FMath::Sin(.13*D-Time*9.5)*Flex;
        const double Drop=FMath::Clamp((Spine[I-1].Z-Floor-3.8)/16.,0.,1.)*Flex;
        const FVector Dir=Out*(1.-.8*Drop)+Across*Sway-Up*(1.25*Drop);
        Spine[I]=Spine[I-1]+Dir.GetSafeNormal()*Step;
        Spine[I].Z=FMath::Max(Spine[I].Z,Floor+SnakeAnatomy::FloorOffset(D)+.12);
    }
    UpdateSkin();
    UpdateFace();
    if (!SnakeCapture) return;
    // Keep the bite in view instead of embedding the first-person lens in clothing.
    const FVector Aim=Point+Out*12.+Up*5.;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(BiteView),false,this);
    Q.AddIgnoredActor(V);
    FVector Desired=Aim+Up*55.;
    double Best=0;
    for (double Angle : {-62.,62.,-30.,30.,90.,-90.})
    {
        const FVector End=Aim+Out.RotateAngleAxis(Angle,Up)*101.+Up*48.;
        FHitResult Hit;
        const bool Blocked=GetWorld()->SweepSingleByChannel(Hit,Aim,End,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(4.f),Q);
        const double Score=Blocked ? Hit.Time : 1.;
        if (Score>Best) { Desired=FMath::Lerp(Aim,End,Score*.94); Best=Score; }
        if (!Blocked) break;
    }
    BiteCamera=BiteCamera.IsZero() ? Desired : FMath::VInterpTo(BiteCamera,Desired,GetWorld()->GetDeltaSeconds(),12.f);
    FHitResult Wall;
    if (GetWorld()->LineTraceSingleByChannel(Wall,Aim,BiteCamera,ECC_Camera,Q)) BiteCamera=Desired;
    SnakeCapture->SetWorldLocationAndRotation(BiteCamera,(Aim-BiteCamera).Rotation());
}

void ASnakePawn::ReleaseBite()
{
    if (!IsHolding()) return;
    AVictim* V=Held.Get();
    FVector Landing=PreBite;
    if (V)
    {
        // Drop on clear walkable floor near the moving victim, not inside a
        // capsule or on the other side of a cabinet. Keep the last safe fallback.
        const FVector Base=V->GetActorLocation()-FVector(0,0,88);
        FCollisionQueryParams Q(SCENE_QUERY_STAT(BiteDrop),false,this);
        Q.AddIgnoredActor(V);
        for (double Angle : {0.,45.,-45.,90.,-90.,135.,-135.,180.})
        {
            const FVector P=Base-V->GetActorForwardVector().RotateAngleAxis(Angle,FVector::UpVector)*66.;
            FHitResult Floor;
            if (!GetWorld()->LineTraceSingleByChannel(Floor,P+FVector(0,0,16),P-FVector(0,0,18),ECC_Pawn,Q)
                || Floor.bStartPenetrating || Floor.ImpactNormal.Z<.7) continue;
            const FVector Candidate=Floor.ImpactPoint+FVector(0,0,3.95);
            if (GetWorld()->OverlapBlockingTestByChannel(Candidate,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(3.9f),Q)) continue;
            if (GetWorld()->LineTraceTestByChannel(Base+FVector(0,0,15),Candidate,ECC_Pawn,Q)) continue;
            Landing=Candidate;
            break;
        }
        V->Released();
        const double Yaw=(V->GetActorLocation()-Landing).Rotation().Yaw;
        SetActorRotation(FRotator(0,Yaw,0));
        if (Controller) Controller->SetControlRotation(FRotator(18,Yaw,0));
    }
    UE_LOG(LogTemp,Display,TEXT("SNAKE HOLD release=%s elapsed=%.3f distance=%.1f bites=%d"),V ? *V->GetVictimName() : TEXT("gone"),
        GetWorld()->GetTimeSeconds()-HoldEnd+10., V ? FVector::Dist2D(Landing,V->GetActorLocation()) : 0.,BiteCount);
    Held.Reset(); HoldEnd=0.; BiteCooldown=0;
    SetTickGroup(TG_PrePhysics);
    SetActorLocation(Landing);
    SetActorEnableCollision(true);
    ConsumeMovementInputVector();
    FloatingMovement->Activate();
    ResetBody();
    ShowMessage(TEXT("Released! Bite again or chase someone else."),1.5f);
}
