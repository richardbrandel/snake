#include "PriyaDress.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace { constexpr int32 Sides=128, Rows=48; }

FVector PriyaDress::RightHem(UProceduralMeshComponent* Dress)
{
    // The rightmost fold just above the gold hem, on the animated surface.
    const int32 Index=(Rows-3)*(Sides+1)+3*Sides/4;
    return Dress->GetComponentTransform().TransformPosition(Dress->GetProcMeshSection(0)->ProcVertexBuffer[Index].Position);
}

UProceduralMeshComponent* PriyaDress::Create(USkeletalMeshComponent* Body)
{
    if (!Body || Body->GetBoneIndex(TEXT("spine_03")) == INDEX_NONE) return nullptr;
    auto* Silk = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/EngineDebugMaterials/VertexColorMaterial.VertexColorMaterial"));
    if (!Silk) return nullptr;
    auto* Dress = NewObject<UProceduralMeshComponent>(Body->GetOwner());
    Dress->SetupAttachment(Body);
    Dress->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Dress->SetGenerateOverlapEvents(false);
    Dress->SetCanEverAffectNavigation(false);
    Dress->SetMaterial(0, Silk);
    Dress->RegisterComponent();
    Update(Dress, Body);
    return Dress;
}

void PriyaDress::Update(UProceduralMeshComponent* Dress, USkeletalMeshComponent* Body)
{
    if (!Dress || !Body) return;
    auto Joint = [Body](FName Name) { return Body->GetSocketTransform(Name, RTS_Component).GetLocation(); };
    const FVector Waist = Joint(TEXT("spine_03")), Hip = Joint(TEXT("pelvis"));
    const FVector L = Joint(TEXT("thigh_l")), R = Joint(TEXT("thigh_r"));
    const FVector KL = Joint(TEXT("calf_l")), KR = Joint(TEXT("calf_r"));
    const FVector AL = Joint(TEXT("foot_l")), AR = Joint(TEXT("foot_r"));
    const FVector Shoulder = Joint(TEXT("upperarm_l")), Chest = Joint(TEXT("spine_05"));
    // Priya's fitted mesh: +X is her left, +Y is forward. Follow torso twist separately.
    const FVector X = (L-R).GetSafeNormal2D(), Y = FVector::CrossProduct(FVector::UpVector,X);
    const FVector SX = (Shoulder-Joint(TEXT("upperarm_r"))).GetSafeNormal2D();
    const FVector SY = FVector::CrossProduct(FVector::UpVector,SX);
    const FLinearColor Ruby(.26f,.003f,.018f), Teal(.004f,.095f,.09f), Gold(.75f,.37f,.05f);
    TArray<FVector> V,N;
    TArray<FLinearColor> Dye;
    TArray<int32> T;
    // Angular/across tangent x length tangent points out; reverse for UE front faces.
    auto Stitch = [&](int32 Start, int32 Columns, int32 PanelRows, bool Closed)
    {
        for (int32 I=0; I<PanelRows; ++I)
        for (int32 J=0; J<Columns; ++J)
        {
            const int32 A=Start+I*(Columns+1)+J, B=A+Columns+1;
            T.Append({A,B,A+1,A+1,B,B+1});
            const FVector Normal=FVector::CrossProduct(V[A+1]-V[A],V[B]-V[A]).GetSafeNormal();
            for (int32 K : {A,A+1,B,B+1}) N[K]+=Normal;
        }
        if (Closed) for (int32 I=0; I<=PanelRows; ++I)
        {
            const int32 A=Start+I*(Columns+1);
            N[A]=N[A+Columns]=N[A]+N[A+Columns];
        }
    };
    // Rings follow both legs. Expand the silhouette along the stride, not radially.
    for (int32 I=0; I<=Rows; ++I)
    {
        const double U=I/double(Rows), K=FMath::Clamp((U-.16)/.45,0.,1.), F=FMath::Max(0.,(U-.61)/.39);
        const FVector Left=FMath::Lerp(FMath::Lerp(L,KL,K),AL,F);
        const FVector Right=FMath::Lerp(FMath::Lerp(R,KR,K),AR,F);
        const double H=FMath::Min(U/.23,1.);
        FVector Centre=FMath::Lerp(Waist-Y*1.4,(Left+Right)*.5,H);
        Centre.Z=FMath::Lerp(Waist.Z,FMath::Min(AL.Z,AR.Z)+3.,U);
        const FVector Stride=(Left-Right)*.5;
        const double Width=FMath::Max(18.7+5.8*H+3.*U,FMath::Abs(Stride|X)+12.);
        const double Depth=14.3+2.6*H+5.*U+FMath::Abs(Stride|Y);
        for (int32 J=0; J<=Sides; ++J)
        {
            const double A=2.*PI*J/Sides, C=FMath::Cos(A), S=FMath::Sin(A);
            const double Fold=(.22+U)*(.92*FMath::Cos(16*A)+1.45*FMath::Pow(FMath::Max(C,0.),16.)*FMath::Cos(32*A));
            V.Add(Centre+X*(S*(Width+Fold))+Y*(C*(Depth+Fold)+.54*S*(Stride|Y)));
            FLinearColor Shade=Ruby;
            if (I<=1 || I==43 || I==47 || I==48) Shade=Gold;
            else if (I>=42) Shade=(I==45 && J%4==0) ? Gold : Teal;
            else if (I%7==4 && (J+4*(I/7))%8==0) Shade=Gold;
            Dye.Add(Shade);
        }
    }
    N.SetNumZeroed(V.Num());
    Stitch(0,Sides,Rows,true);

    // Gathered pallu: wrap from the right hip, pleat over the left shoulder,
    // then fan out behind. Control points are offsets from the animated rig in cm.
    struct FPanel { FVector P, Across; };
    const FPanel Path[]={
        {Hip-X*13+Y*15,-X*10-Y*8}, {Waist-X*8+Y*14,-X*13-Y*6},
        {Joint(TEXT("spine_04"))+SY*15,-SX*15}, {Chest+SX*6+SY*17,-SX*11+SY*4},
        {Shoulder-SX*4+SY*13+FVector(0,0,5),-SX*7+SY*2},
        {Shoulder-SX*3+FVector(0,0,12),-SX*7+FVector(0,0,1.5)},
        {Shoulder-SX*3-SY*12+FVector(0,0,7),-SX*7},
        {Chest+SX*11-SY*14,-SX*9-SY*2}, {Waist+X*10-Y*18,-X*11-Y*3},
        {Hip+X*10-Y*20,-X*12-Y*3}, {Hip+X*11-Y*23-FVector(0,0,20),-X*13-Y*3},
        {Hip+X*12-Y*26-FVector(0,0,32),-X*14-Y*3+FVector(0,0,3)}
    };
    constexpr int32 Across=32, Steps=4*(UE_ARRAY_COUNT(Path)-1);
    const int32 Start=V.Num();
    for (int32 I=0; I<=Steps; ++I)
    {
        const int32 P=FMath::Min(I/4,Steps/4-1);
        const double Blend=I*.25-P;
        const FVector Mid=FMath::Lerp(Path[P].P,Path[P+1].P,Blend);
        const FVector Span=FMath::Lerp(Path[P].Across,Path[P+1].Across,Blend);
        const FVector Out=FVector::CrossProduct(Span,Path[P+1].P-Path[P].P).GetSafeNormal();
        for (int32 J=0; J<=Across; ++J)
        {
            const double U=2.*J/Across-1.;
            V.Add(Mid+Span*U+Out*(.65*FMath::Cos(5.*PI*U)));
            const int32 Edge=FMath::Min(J,Across-J);
            const bool Trim=Edge<=1 || Edge==4 || I==Steps || I==Steps-3;
            const bool Motif=I%6==2 && (J+3*(I/6))%6==1;
            Dye.Add(Trim || Motif ? Gold : (Edge<4 || I>Steps-3 ? Ruby : Teal));
        }
    }
    N.SetNumZeroed(V.Num());
    Stitch(Start,Across,Steps,false);
    for (FVector& Normal : N) Normal.Normalize();
    if (!Dress->GetNumSections())
        Dress->CreateMeshSection_LinearColor(0,V,T,N,{},Dye,{},false,false);
    else
        Dress->UpdateMeshSection_LinearColor(0,V,N,{},Dye,{},false);
}
