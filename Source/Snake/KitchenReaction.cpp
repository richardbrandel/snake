#include "Victim.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"

FVector AVictim::EyeCentre() const
{
    if (Face && Face->DoesSocketExist(TEXT("FACIAL_L_Eye")) && Face->DoesSocketExist(TEXT("FACIAL_R_Eye")))
        return (Face->GetSocketLocation(TEXT("FACIAL_L_Eye"))+Face->GetSocketLocation(TEXT("FACIAL_R_Eye")))*.5;
    return GetActorLocation()+GetActorForwardVector()*8.+FVector(0,0,bFemale ? 70 : 78);
}

void AVictim::StartStumble()
{
    Shock = 1.65f;
    PanicDelay = 0;
    StumbleStart = GetActorLocation();
    // Use the same swept escape search as panic so there is room to backpedal.
    StumbleStep = (MoveTarget-StumbleStart).GetClampedToMaxSize(82.);
    const APawn* Snake = UGameplayStatics::GetPlayerPawn(this,0);
    const FVector Toward = Snake ? (Snake->GetActorLocation()-StumbleStart).GetSafeNormal2D() : GetActorForwardVector();
    SetActorRotation(Toward.Rotation());
    if (!StumbleStep.IsNearlyZero())
    {
        PlayAnim(JogAnim,true);
        if (MayaBody) MayaBody->SetPlayRate(-.77f);
    }
    // Deliberately cartoon pop-eyes, without changing the MetaHuman face rig.
    auto* Sphere = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Base = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SnakeSurface/M_Plaster.M_Plaster"));
    if (!MayaActor || !Sphere || !Base) return;
    for (int32 i=0;i<6;++i)
    {
        auto* Part = NewObject<UStaticMeshComponent>(MayaActor);
        Part->SetupAttachment(MayaActor->GetRootComponent());
        Part->SetStaticMesh(Sphere);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(false);
        auto* Mat = UMaterialInstanceDynamic::Create(Base,Part);
        Mat->SetVectorParameterValue(TEXT("Color"), i%3==1 ? FLinearColor(.008f,.004f,.002f) : FLinearColor::White);
        Part->SetMaterial(0,Mat);
        Part->RegisterComponent();
        ShockEyes.Add(Part);
    }
    UE_LOG(LogTemp,Display,TEXT("KITCHEN POP %s eyeSocket=%d centre=%s"), *VictimName,
        Face && Face->DoesSocketExist(TEXT("FACIAL_L_Eye")), *(EyeCentre()-GetActorLocation()).ToString());
    UpdateStumble(0);
}

void AVictim::UpdateStumble(float Dt)
{
    const float Before = 1.65f-Shock;
    Shock = FMath::Max(0.f,Shock-Dt);
    const float T = 1.65f-Shock;
    auto Steps = [](float Time)
    {
        return .6f*FMath::SmoothStep(0.f,.29f,Time)+.4f*FMath::SmoothStep(.34f,.74f,Time);
    };
    if (Before < .74f)
    {
        AddActorWorldOffset(StumbleStep*(Steps(T)-Steps(Before)),true);
        FollowFloorSupport();
        if (T >= .74f)
        {
            PlayAnim(IdleAnim,true);
            UE_LOG(LogTemp,Display,TEXT("KITCHEN STUMBLE %s travel=%.1fcm"), *VictimName, FVector::Dist2D(StumbleStart,GetActorLocation()));
        }
    }
    if (MayaActor)
    {
        const float Lean = FMath::Sin(PI*FMath::Clamp(T/.76f,0.f,1.f));
        MayaActor->SetActorRelativeRotation(FRotator(0,-90, -8.f*Lean));
    }
    const FVector F = GetActorForwardVector(), R = GetActorRightVector(), U = FVector::UpVector;
    const FVector Centre = EyeCentre();
    const float Pop = FMath::SmoothStep(0.f,.12f,T)*FMath::SmoothStep(0.f,.18f,Shock);
    for (int i=0;i<ShockEyes.Num();++i)
    {
        auto* Part = ShockEyes[i];
        if (Shock<=0) { Part->DestroyComponent(); continue; }
        const FVector Eye = Centre + R*(i<3 ? -3.25 : 3.25) + F*(1.4*Pop);
        const FVector Off = i%3==0 ? FVector::ZeroVector : i%3==1 ? F*2.84-U*.65 : F*3.48-U*.32-R*.27;
        Part->SetWorldLocation(Eye+Off*Pop);
        Part->SetWorldScale3D(FVector((i%3==0 ? .064 : i%3==1 ? .018 : .005)*FMath::Max(.001f,Pop)));
    }
    if (Shock<=0) { ShockEyes.Reset(); Retarget(); }
}
