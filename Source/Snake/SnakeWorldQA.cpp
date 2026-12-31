// Opt-in gameplay RULE checks, not a player-navigation or visual-quality test.
// GameMode calls StartGameplayCheck only for -SnakeGameplayCheck. No map saves.
// Each first entry and reentry calls normal EnterRoom, waits 6.25 game seconds,
// and inspects the real post-emergence pawn. Range/return tests then explicitly
// TELEPORT the test pawn: these placements do not demonstrate chasing, route
// reachability, collision-free player traversal, animation quality, or clothing.
// Missing/visible fallback characters FAIL structural checks; screenshots remain
// necessary to accept appearance even when all structural checks pass.
#include "SnakeWorld.h"
#include "SnakePawn.h"
#include "SnakeCastRoster.h"
#include "Victim.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
constexpr float EmergenceWait=6.25f;

// Choose an unambiguous target before the bite, using only the ordinary reach
// and facing conditions. Never move the victim or change the 245cm bite reach.
bool FindBitePlacement(const TArray<AVictim*>& Victims,AVictim*& Target,FVector& Location,FVector& Forward)
{
    for (AVictim* V : Victims)
    {
        if (!IsValid(V) || V->IsBitten()) continue;
        for (int Angle=0; Angle<16; ++Angle)
        {
            const FVector Offset=FVector(60,0,0).RotateAngleAxis(Angle*22.5f,FVector::UpVector);
            const FVector Test=V->GetActorLocation()+Offset-FVector(0,0,88.f-3.95f);
            const FVector Facing=(V->GetActorLocation()-Test).GetSafeNormal2D();
            const float TargetDistance=FVector::Distance(Test,V->GetActorLocation());
            bool bNearest=TargetDistance<245.f;
            for (AVictim* Other : Victims)
            {
                if (!IsValid(Other) || Other==V || Other->IsBitten()) continue;
                const FVector To=Other->GetActorLocation()-Test;
                if (To.Size()<=TargetDistance+.01f && FVector::DotProduct(Facing,To.GetSafeNormal())>=-.35f)
                    bNearest=false;
            }
            if (bNearest) { Target=V; Location=Test; Forward=Facing; return true; }
        }
    }
    return false;
}

bool HasVisibleAssembledBody(AVictim* Victim)
{
    if (!Victim->HasCharacterVisual()) return false;
    TArray<AActor*> Attached;
    Victim->GetAttachedActors(Attached);
    for (AActor* Actor : Attached)
    {
        if (!IsValid(Actor) || Actor->IsHidden()) continue;
        TArray<USkeletalMeshComponent*> Meshes;
        Actor->GetComponents<USkeletalMeshComponent>(Meshes);
        for (USkeletalMeshComponent* Mesh : Meshes)
            if (Mesh && Mesh->GetFName()==TEXT("Body") && Mesh->GetSkeletalMeshAsset()
                && Mesh->IsVisible() && !Mesh->bHiddenInGame) return true;
    }
    return false;
}

bool HasVisibleFallback(AVictim* Victim)
{
    // The assembled actor is a child actor. Meshes directly owned by AVictim
    // are the old mannequin/procedural fallback and must not render.
    TArray<USkeletalMeshComponent*> Skeletons;
    Victim->GetComponents<USkeletalMeshComponent>(Skeletons);
    for (USkeletalMeshComponent* Mesh : Skeletons)
        if (Mesh && Mesh->GetSkeletalMeshAsset() && Mesh->IsVisible() && !Mesh->bHiddenInGame) return true;
    TArray<UStaticMeshComponent*> Parts;
    Victim->GetComponents<UStaticMeshComponent>(Parts);
    for (UStaticMeshComponent* Mesh : Parts)
        if (Mesh && Mesh->GetStaticMesh() && Mesh->IsVisible() && !Mesh->bHiddenInGame) return true;
    return false;
}
}

void ASnakeWorld::GameplayQACheck(const TCHAR* Check,bool bPassed,const FString& Detail)
{
    ++GameplayQAChecks;
    if (bPassed)
    {
        UE_LOG(LogTemp,Display,TEXT("SNAKE QA PASS room=%d check=%s %s"),GameplayQARoom,Check,*Detail);
    }
    else
    {
        ++GameplayQAFailures;
        UE_LOG(LogTemp,Error,TEXT("SNAKE QA FAIL room=%d check=%s %s"),GameplayQARoom,Check,*Detail);
    }
}

void ASnakeWorld::StartGameplayCheck()
{
    if (bGameplayQARunning || !FParse::Param(FCommandLine::Get(),TEXT("SnakeGameplayCheck"))) return;
    bGameplayQARunning=true;
    GameplayQARoom=0; GameplayQAStage=0; GameplayQAChecks=0; GameplayQAFailures=0; GameplayQARoomsChecked=0;
    FMath::RandInit(6319); FMath::SRandInit(6319);
    UE_LOG(LogTemp,Display,TEXT("SNAKE QA BEGIN scope=state_range_bite_return_persistence test_teleports=1 navigation_verified=0 visual_quality_verified=0 emergence_wait=6.25s seed=6319"));
    GameplayQACheck(TEXT("preflight_world"),IsValid(Snake) && Rooms.Num()==9,
        FString::Printf(TEXT("snake=%s rooms=%d expected_rooms=9"),*GetNameSafe(Snake),Rooms.Num()));
    GameplayQACheck(TEXT("fresh_progress"),GetVisitedCount()==0 && !IsComplete(),
        FString::Printf(TEXT("visited=%d complete=%d"),GetVisitedCount(),IsComplete()));
    TSet<FString> Names;
    bool bRosterValid=true;
    for (const FSnakeCastEntry& Person : SnakeCast)
    {
        bRosterValid &= Rooms.IsValidIndex(Person.Room) && !Names.Contains(Person.Name);
        Names.Add(Person.Name);
    }
    GameplayQACheck(TEXT("roster_names_unique"),bRosterValid,
        FString::Printf(TEXT("authored_people=%d"),int32(UE_ARRAY_COUNT(SnakeCast))));
    if (GameplayQAFailures) { FinishGameplayCheck(); return; }
    GetWorldTimerManager().SetTimer(GameplayQATimer,this,&ASnakeWorld::GameplayQAStep,.25f,false);
}

void ASnakeWorld::GameplayQAVerifyRoom(bool bReentry)
{
    const FRoomRuntime& Room=Rooms[GameplayQARoom];
    const float Waited=GetWorld()->GetTimeSeconds()-GameplayQAEntryTime;
    GameplayQACheck(TEXT("normal_entry_wait"),Waited>=6.f && CurrentRoom==GameplayQARoom && Snake->IsEmerged(),
        FString::Printf(TEXT("seconds=%.3f current=%d reentry=%d"),Waited,CurrentRoom,bReentry));
    GameplayQAExit=Snake->GetActorLocation();
    const float OpeningDistance=FVector::Dist2D(GameplayQAExit,Room.Opening);
    GameplayQACheck(TEXT("emergence_within_return_range"),OpeningDistance<=230.f,
        FString::Printf(TEXT("distance=%.3f limit=230 head=%s"),OpeningDistance,*GameplayQAExit.ToCompactString()));
    const float ExpectedZ=Room.Center.Z+(GameplayQARoom==2 ? 13.95f : 3.95f);
    GameplayQACheck(TEXT("emergence_floor_level"),FMath::Abs(GameplayQAExit.Z-ExpectedZ)<=1.f,
        FString::Printf(TEXT("head_z=%.3f expected=%.3f tolerance=1cm"),GameplayQAExit.Z,ExpectedZ));
    FCollisionObjectQueryParams Objects;
    Objects.AddObjectTypesToQuery(ECC_WorldStatic); Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(SnakeQASupport),false,Snake);
    FHitResult Support;
    const bool bSupport=GetWorld()->LineTraceSingleByObjectType(Support,GameplayQAExit+FVector(0,0,5),
        GameplayQAExit-FVector(0,0,30),Objects,Query);
    GameplayQACheck(TEXT("emergence_actual_support"),bSupport && !Support.bStartPenetrating
        && Support.ImpactNormal.Z>=.55f && FMath::Abs(GameplayQAExit.Z-Support.ImpactPoint.Z-3.95f)<=1.f,
        FString::Printf(TEXT("actor=%s component=%s clearance=%.3f penetrating=%d normal_z=%.3f"),
            *GetNameSafe(Support.GetActor()),*GetNameSafe(Support.GetComponent()),
            GameplayQAExit.Z-Support.ImpactPoint.Z,Support.bStartPenetrating,Support.ImpactNormal.Z));

    TSet<FString> Expected,Actual;
    for (const FSnakeCastEntry& Person : SnakeCast) if (Person.Room==GameplayQARoom) Expected.Add(Person.Name);
    int32 Live=0;
    for (AVictim* V : Room.Victims)
    {
        if (!IsValid(V)) continue;
        ++Live; Actual.Add(V->GetVictimName());
        GameplayQACheck(TEXT("assembled_visual_wiring"),HasVisibleAssembledBody(V) && !HasVisibleFallback(V),
            FString::Printf(TEXT("name=%s assembled=%d visible_fallback=%d image_review_still_required=1"),
                *V->GetVictimName(),HasVisibleAssembledBody(V),HasVisibleFallback(V)));
    }
    bool bNamesMatch=Actual.Num()==Expected.Num();
    for (const FString& Name : Expected) bNamesMatch &= Actual.Contains(Name);
    GameplayQACheck(TEXT("live_cast_matches_roster"),Expected.Num()>0 && Live==Expected.Num() && bNamesMatch,
        FString::Printf(TEXT("actual=%d expected=%d unique_names=%d reentry=%d"),Live,Expected.Num(),Actual.Num(),bReentry));
}

void ASnakeWorld::GameplayQAPlaceSnake(const FVector& Location,const FVector& Forward,const TCHAR* Reason)
{
    UE_LOG(LogTemp,Display,TEXT("SNAKE QA TEST_PLACEMENT room=%d reason=%s from=%s to=%s teleport=1 navigation_claim=0"),
        GameplayQARoom,Reason,*Snake->GetActorLocation().ToCompactString(),*Location.ToCompactString());
    if (UFloatingPawnMovement* Movement=Snake->FindComponentByClass<UFloatingPawnMovement>()) Movement->StopMovementImmediately();
    Snake->ConsumeMovementInputVector();
    Snake->SetActorLocation(Location,false,nullptr,ETeleportType::TeleportPhysics);
    Snake->SetActorRotation(Forward.GetSafeNormal2D().Rotation());
    Snake->ResetBody();
}

void ASnakeWorld::GameplayQAStep()
{
    if (!bGameplayQARunning) return;
    if (!IsValid(Snake) || !Rooms.IsValidIndex(GameplayQARoom))
    {
        GameplayQACheck(TEXT("step_state_valid"),false,TEXT("snake or room became invalid"));
        FinishGameplayCheck(); return;
    }
    if (GameplayQAStage==0 && FParse::Param(FCommandLine::Get(),TEXT("SnakeTunnelCheck")))
    {
        EnterSewer();
        const FVector Direction=TunnelDirections[GameplayQARoom];
        GameplayQAPlaceSnake(TunnelPoints[GameplayQARoom]-Direction*320.f+FVector(0,0,3.95f),
            Direction,TEXT("sewer_approach_before_swept_movement"));
        if (Snake->GetController()) Snake->GetController()->SetControlRotation(FRotator(-10,Direction.Rotation().Yaw,0));
        GameplayQAStage=-1;
        // Wait out the normal cooldown, then drive via pawn movement in Tick.
        GetWorldTimerManager().SetTimer(GameplayQATimer,this,&ASnakeWorld::GameplayQAStep,7.f,false);
        return;
    }
    if (GameplayQAStage==-1)
    {
        GameplayQACheck(TEXT("swept_tunnel_entry"),CurrentRoom==GameplayQARoom,
            FString::Printf(TEXT("expected=%d actual=%d"),GameplayQARoom,CurrentRoom));
        if (CurrentRoom!=GameplayQARoom) { FinishGameplayCheck(); return; }
        GameplayQAStage=1;
        GameplayQAEntryTime=GetWorld()->GetTimeSeconds();
        GetWorldTimerManager().SetTimer(GameplayQATimer,this,&ASnakeWorld::GameplayQAStep,EmergenceWait,false);
        return;
    }
    if (GameplayQAStage==0 || GameplayQAStage==2)
    {
        EnterRoom(GameplayQARoom); // Real cast spawn, panic, fixture route and split state.
        GameplayQAEntryTime=GetWorld()->GetTimeSeconds();
        ++GameplayQAStage;
        GetWorldTimerManager().SetTimer(GameplayQATimer,this,&ASnakeWorld::GameplayQAStep,EmergenceWait,false);
        return;
    }

    FRoomRuntime& Room=Rooms[GameplayQARoom];
    if (GameplayQAStage!=4) GameplayQAVerifyRoom(GameplayQAStage==3);
    if (GameplayQAStage==1)
    {
        GameplayQABittenName.Reset();
        const int32 Before=GetVisitedCount();
        const FVector Far=Room.Center+FVector(2500,0,3.95f);
        GameplayQAPlaceSnake(Far,FVector::ForwardVector,TEXT("far_bite_before_any_room_victim_bitten"));
        float Nearest=BIG_NUMBER;
        for (AVictim* V : Room.Victims)
            if (IsValid(V) && !V->IsBitten()) Nearest=FMath::Min(Nearest,float(FVector::Distance(Far,V->GetActorLocation())));
        GameplayQACheck(TEXT("far_bite_setup"),Nearest>245.f && Nearest<BIG_NUMBER,
            FString::Printf(TEXT("nearest_unbitten=%.3f reach=245"),Nearest));
        FString Line;
        const bool bFarHit=TryBite(Snake->GetActorLocation(),Snake->GetActorForwardVector(),Line);
        GameplayQACheck(TEXT("far_bite_misses"),!bFarHit && GetVisitedCount()==Before,
            FString::Printf(TEXT("hit=%d progress_before=%d after=%d"),bFarHit,Before,GetVisitedCount()));

        AVictim* Target=nullptr;
        FVector TestLocation,TestForward;
        const bool bPlacement=FindBitePlacement(Room.Victims,Target,TestLocation,TestForward);
        GameplayQACheck(TEXT("near_bite_setup"),bPlacement,TEXT("unambiguous live target at60cm horizontal distance; ordinary245cm reach unchanged"));
        if (bPlacement)
        {
            GameplayQABittenName=Target->GetVictimName(); // Capture identity BEFORE biting/destruction.
            GameplayQAPlaceSnake(TestLocation,TestForward,TEXT("60cm_beside_live_target"));
            UE_LOG(LogTemp,Display,TEXT("SNAKE QA BITE_TARGET room=%d name=%s horizontal=%.3f distance3d=%.3f"),
                GameplayQARoom,*GameplayQABittenName,FVector::Dist2D(TestLocation,Target->GetActorLocation()),
                FVector::Distance(TestLocation,Target->GetActorLocation()));
            const bool bHit=TryBite(Snake->GetActorLocation(),Snake->GetActorForwardVector(),Line);
            GameplayQACheck(TEXT("normal_bite_hits_target"),bHit && Target->IsBitten(),
                FString::Printf(TEXT("target=%s hit=%d target_bitten=%d"),*GameplayQABittenName,bHit,Target->IsBitten()));
        }
        GameplayQACheck(TEXT("room_progress_increments"),Before==GameplayQARoom && GetVisitedCount()==Before+1 && Room.bBitten,
            FString::Printf(TEXT("before=%d after=%d expected=%d"),Before,GetVisitedCount(),GameplayQARoom+1));

        GameplayQACheck(TEXT("hold_blocks_exit"),Snake->IsHolding() && !RequestSlipAway(),TEXT("cannot escape during bite"));
        GameplayQAStage=4;
        GetWorldTimerManager().SetTimer(GameplayQATimer,this,&ASnakeWorld::GameplayQAStep,10.2f,false);
        return;
    }
    if (GameplayQAStage==4)
    {
        GameplayQACheck(TEXT("released"),Snake->BiteReady() && Snake->GetActorEnableCollision(),TEXT("movement collision restored"));
        const FVector Far=Room.Center+FVector(2500,0,3.95f);
        GameplayQAPlaceSnake(Far,FVector::ForwardVector,TEXT("far_return_rejection"));
        const bool bFarReturn=RequestSlipAway();
        GameplayQACheck(TEXT("far_return_rejected"),!bFarReturn && CurrentRoom==GameplayQARoom,
            FString::Printf(TEXT("accepted=%d distance=%.3f limit=230"),bFarReturn,FVector::Dist2D(Far,Room.Opening)));
        GameplayQAPlaceSnake(GameplayQAExit,FVector::RightVector,TEXT("near_opening_return_acceptance"));
        const bool bNearReturn=RequestSlipAway();
        GameplayQACheck(TEXT("near_return_accepted"),bNearReturn && CurrentRoom==-2 && Room.Victims.IsEmpty() && AllVictims.IsEmpty(),
            FString::Printf(TEXT("accepted=%d current=%d room_live=%d all_live=%d"),bNearReturn,CurrentRoom,Room.Victims.Num(),AllVictims.Num()));
        GameplayQACheck(TEXT("bitten_name_recorded"),!GameplayQABittenName.IsEmpty() && BittenCharacters.Contains(GameplayQABittenName),
            FString::Printf(TEXT("name=%s progress=%d"),*GameplayQABittenName,GetVisitedCount()));
        GameplayQAStage=2;
    }
    else // Stage3: freshly spawned cast must restore the exact bitten NAME.
    {
        AVictim* Restored=nullptr;
        for (AVictim* V : Room.Victims)
            if (IsValid(V) && V->GetVictimName()==GameplayQABittenName) { Restored=V; break; }
        GameplayQACheck(TEXT("reentry_restores_bitten_name"),Restored && Restored->IsBitten(),
            FString::Printf(TEXT("name=%s found=%d bitten=%d"),*GameplayQABittenName,Restored!=nullptr,Restored ? Restored->IsBitten() : false));
        GameplayQACheck(TEXT("reentry_keeps_room_progress"),Room.bBitten && GetVisitedCount()==GameplayQARoom+1,
            FString::Printf(TEXT("visited=%d expected=%d"),GetVisitedCount(),GameplayQARoom+1));
        const bool bReturned=RequestSlipAway();
        GameplayQACheck(TEXT("reentry_return"),bReturned && CurrentRoom==-2,
            FString::Printf(TEXT("accepted=%d current=%d"),bReturned,CurrentRoom));
        ++GameplayQARoomsChecked;
        ++GameplayQARoom;
        GameplayQAStage=0;
        if (GameplayQARoom>=Rooms.Num()) { FinishGameplayCheck(); return; }
    }
    GetWorldTimerManager().SetTimer(GameplayQATimer,this,&ASnakeWorld::GameplayQAStep,.25f,false);
}

void ASnakeWorld::FinishGameplayCheck()
{
    GetWorldTimerManager().ClearTimer(GameplayQATimer);
    GameplayQACheck(TEXT("all_nine_complete"),GameplayQARoomsChecked==9 && GetVisitedCount()==9 && IsComplete(),
        FString::Printf(TEXT("rooms_checked=%d visited=%d complete=%d"),GameplayQARoomsChecked,GetVisitedCount(),IsComplete()));
    UE_LOG(LogTemp,Display,TEXT("SNAKE QA SUMMARY result=%s checks=%d failures=%d rooms_checked=%d visited=%d complete=%d navigation_verified=0 visual_quality_verified=0"),
        GameplayQAFailures==0 ? TEXT("PASS") : TEXT("FAIL"),GameplayQAChecks,GameplayQAFailures,
        GameplayQARoomsChecked,GetVisitedCount(),IsComplete());
    bGameplayQARunning=false;
    // Orderly shutdown, no editor map save. Nonzero process status on any failure.
    FPlatformMisc::RequestExitWithStatus(false,GameplayQAFailures==0 ? uint8(0) : uint8(1),TEXT("SnakeGameplayCheck"));
}
