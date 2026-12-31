#include "SnakeFixtures.h"

#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace
{
constexpr int32 Sides = 96;

// A closed cross-section loop, revolved as circular/elliptical/superelliptic
// contours. The profile starts on the bore, climbs the INSIDE, crosses the
// rounded lip, descends the OUTSIDE, then returns under the ceramic to the bore.
// Unlike a capped cylinder there are no triangles across either opening.
struct FContour
{
    float X, Y, Z, Exponent;
};

FVector ContourPoint(const FContour& P, int32 J)
{
    const double A = 2. * PI * (J % Sides) / Sides;
    const double C = FMath::Cos(A), S = FMath::Sin(A);
    const double Power = 2. / P.Exponent;
    return FVector(P.X * FMath::Sign(C) * FMath::Pow(FMath::Abs(C),Power),
        P.Y * FMath::Sign(S) * FMath::Pow(FMath::Abs(S),Power), P.Z);
}

UProceduralMeshComponent* Surface(AActor* Owner, USceneComponent* Root,
    const FVector& Location, float Yaw, const TArray<FContour>& Profile,
    UMaterialInterface* Material, bool bCollision, const TCHAR* Label)
{
    if (!ensure(Owner && Root && Profile.Num() >= 3)) return nullptr;
    TArray<FVector> V, N;
    TArray<FVector2D> UV;
    TArray<int32> T;
    const int32 Stride = Sides + 1;
    const int32 Count = Profile.Num() * Stride;
    V.Reserve(Count); UV.Reserve(Count); N.Init(FVector::ZeroVector,Count);
    for (int32 I=0; I<Profile.Num(); ++I)
    {
        const FContour& P = Profile[I];
        if (!ensure(P.X >= 9.f && P.Y >= 9.f && P.Exponent >= 2.f)) return nullptr;
        for (int32 J=0; J<=Sides; ++J)
        {
            V.Add(ContourPoint(P,J));
            UV.Add(FVector2D(float(J)/Sides,float(I)/Profile.Num()));
            if (J<Sides)
            {
                const int32 A=I*Stride+J, B=((I+1)%Profile.Num())*Stride+J;
                T.Append({A,B,A+1,A+1,B,B+1});
            }
        }
    }
    // Area-weighted surface normals handle both inward-facing bowl walls and
    // outward-facing pedestal walls. Winding is profile tangent x angular tangent.
    for (int32 I=0; I<T.Num(); I+=3)
    {
        const FVector Cross=FVector::CrossProduct(V[T[I+1]]-V[T[I]],V[T[I+2]]-V[T[I]]);
        if (!ensureMsgf(!Cross.ContainsNaN() && Cross.SizeSquared()>1.e-10,
            TEXT("SNAKE FIXTURE degenerate triangle %s index=%d"),Label,I/3)) return nullptr;
        for (int K=0; K<3; ++K) N[T[I+K]]+=Cross;
    }
    for (int32 I=0; I<Profile.Num(); ++I)
    {
        const FVector Seam=N[I*Stride]+N[I*Stride+Sides];
        N[I*Stride]=N[I*Stride+Sides]=Seam;
    }
    for (FVector& Normal : N) Normal.Normalize();

    // UE front faces use the opposite index order to the mathematical cross
    // product above. Keep the outward normals, but reverse rendering/collision
    // winding (matching KismetProceduralMeshLibrary::GenerateBoxMesh).
    for (int32 I=0; I<T.Num(); I+=3) Swap(T[I+1],T[I+2]);

    UProceduralMeshComponent* Mesh=NewObject<UProceduralMeshComponent>(Owner);
    Mesh->SetupAttachment(Root);
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->bUseComplexAsSimpleCollision=true;
    Mesh->bUseAsyncCooking=false;
    Mesh->SetCollisionObjectType(ECC_WorldStatic);
    Mesh->SetCollisionResponseToAllChannels(ECR_Block);
    Mesh->SetCollisionEnabled(bCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCastShadow(bCollision);
    Mesh->SetMaterial(0,Material);
    Mesh->RegisterComponent();
    Mesh->SetWorldLocationAndRotation(Location,FRotator(0,Yaw,0));
    Mesh->CreateMeshSection_LinearColor(0,V,T,N,UV,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),bCollision);
    UE_LOG(LogTemp,Display,TEXT("SNAKE FIXTURE %s vertices=%d triangles=%d shell_collision=%d top_cap=0"),
        Label,V.Num(),T.Num()/3,bCollision);
    return Mesh;
}

UProceduralMeshComponent* DrainRing(AActor* Owner,USceneComponent* Root,const FVector& Centre,
    float Yaw,UMaterialInterface* Metal)
{
    if (!Metal) return nullptr;
    // A real annular drain collar, not a black disc occluding the pipe mouth.
    return Surface(Owner,Root,Centre,Yaw,
        {{9,9,-.4f,2},{9,9,.15f,2},{10.5f,10.5f,.35f,2},
         {11,11,.1f,2},{11,11,-.4f,2}},Metal,false,TEXT("DrainCollar"));
}
}

void SnakeFixtures::SewerPipe(AActor* Owner, USceneComponent* Root, const FVector& Centre,
    const FVector& Direction, UMaterialInterface* Concrete, UMaterialInterface* Iron, UMaterialInterface* Gasket)
{
    // Rotate the open profile's local Z axis down the branch. Its lower arc
    // sits below the channel bed, leaving a flat, unobstructed run into the bore.
    const FQuat Rotation = FQuat::FindBetweenNormals(FVector::UpVector, Direction);
    auto Ring = [&](const TArray<FContour>& Profile, UMaterialInterface* Mat, bool Solid, const TCHAR* Label)
    {
        if (auto* Mesh = Surface(Owner,Root,Centre,0,Profile,Mat,Solid,Label))
            Mesh->SetWorldRotation(Rotation);
    };
    // The square outside of the concrete sleeve closes the wall corners without
    // putting any faces across the circular opening.
    Ring({{55,55,-20,2},{55,55,21,2},{68,68,21,32},{68,68,-20,32}},Concrete,true,TEXT("PipeSleeve"));
    Ring({{52,52,-39,2},{52,52,420,2},{57,57,420,2},{57,57,-27,2},
          {64,64,-29,2},{65,65,-31,2},{65,65,-38,2},{63,63,-41,2},{54,54,-41,2}},
          Iron,true,TEXT("PipeFlange"));
    Ring({{56,56,-42,2},{56,56,-40,2},{58,58,-40,2},{58,58,-42,2}},Gasket,false,TEXT("PipeSeal"));
    for (float D : {38.f, 120.f, 202.f, 284.f})
        Ring({{50,50,D,2},{50,50,D+4,2},{53,53,D+4,2},{53,53,D,2}},Iron,false,TEXT("PipeJoint"));
}

SnakeFixtures::FFixture SnakeFixtures::Sink(AActor* Owner,USceneComponent* Root,
    const FVector& RimCentre,UMaterialInterface* Ceramic,UMaterialInterface* DrainMetal,
    FVector2D Size,float Depth,float Yaw)
{
    // Bounds prevent dimensions that would make the 18cm drain or wall fold.
    Size.X=FMath::Max(Size.X,50.); Size.Y=FMath::Max(Size.Y,40.);
    Depth=FMath::Clamp(Depth,14.f,35.f);
    const float X=Size.X*.5, Y=Size.Y*.5;
    FFixture Result;
    Result.Shell=Surface(Owner,Root,RimCentre,Yaw,
        {{9,9,-Depth-4,2},{9,9,-Depth,2},{11,11,-Depth+.2f,2},
         {X*.66f,Y*.58f,-Depth+1,3},{X-6,Y-6,-7,4},
         {X-4,Y-4,-1,4},{X-3,Y-3,.65f,4},{X-1,Y-1,.65f,4},
         {X,Y,-.5f,4},{X-.6f,Y-.6f,-5,4},
         {X*.70f,Y*.66f,-Depth-2,3},{11,11,-Depth-4,2}},
        Ceramic,true,TEXT("HollowSink"));
    Result.DrainCenter=RimCentre+FVector(0,0,-Depth);
    Result.EmergencePoint=RimCentre;
    Result.Detail=DrainRing(Owner,Root,Result.DrainCenter,Yaw,DrainMetal);
    return Result;
}

SnakeFixtures::FFixture SnakeFixtures::Toilet(AActor* Owner,USceneComponent* Root,
    const FVector& FloorCentre,UMaterialInterface* Ceramic,UMaterialInterface* Seat,float Yaw)
{
    FFixture Result;
    Result.Shell=Surface(Owner,Root,FloorCentre,Yaw,
        {{9,9,0,2},{9,9,16,2},{11,13,20,2},{14,20,27,2},
         {16,24,37,2},{17,25,42,2},{18,27,43.5f,2},
         {20,30,43.5f,2},{21,31,42,2},{21,30,37,2},
         {19,26,30,2},{13,18,21,2},{11,14,11,2},
         {15,20,3,2},{16,21,1,2},{16,21,0,2},{11,12,0,2}},
        Ceramic,true,TEXT("HollowToiletBowlAndPedestal"));
    Result.DrainCenter=FloorCentre+FVector(0,0,16);
    Result.EmergencePoint=FloorCentre+FVector(0,0,44);
    if (Seat)
        Result.Detail=Surface(Owner,Root,FloorCentre,Yaw,
            {{16.5f,24.5f,43.6f,2},{16.5f,24.5f,44.5f,2},{17,25,45.2f,2},
             {20.5f,30,45.2f,2},{21,30.5f,44.5f,2},{21,30.5f,43.6f,2}},
            Seat,false,TEXT("OpenToiletSeat"));
    return Result;
}

SnakeFixtures::FFixture SnakeFixtures::Bathtub(AActor* Owner,USceneComponent* Root,
    const FVector& FloorCentre,UMaterialInterface* Ceramic,UMaterialInterface* Water,float Yaw)
{
    FFixture Result;
    Result.Shell=Surface(Owner,Root,FloorCentre,Yaw,
        {{9,9,0,2},{9,9,14,2},{11,11,14.2f,2},{60,23,15,4},
         {72,29,25,4},{80,33,46,4},{82,34,55,4},
         {83,35,58,4},{87,38,58.5f,4},{90,40,57,4},
         {90,40,8,4},{88,38,2,4},{85,36,0,4},{11,11,0,2}},
        Ceramic,true,TEXT("OpenBathtub"));
    Result.DrainCenter=FloorCentre+FVector(0,0,14);
    Result.EmergencePoint=FloorCentre+FVector(0,0,58);
    if (Water)
        Result.Water=Surface(Owner,Root,FloorCentre,Yaw,
            {{9,9,37.9f,2},{9,9,38,2},{76,30.8f,38,4},{76,30.8f,37.9f,4}},
            Water,false,TEXT("InsetTubWater"));
    return Result;
}
