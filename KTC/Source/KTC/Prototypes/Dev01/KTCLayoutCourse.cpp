#include "KTCLayoutCourse.h"
#include "KTCLayout.h"
#include "KTC.h"
#include "Materials/MaterialInterface.h"

AKTCLayoutCourse::AKTCLayoutCourse()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AKTCLayoutCourse::BuildLayout()
{
    const KTC::Dev01::FLayout Layout = KTC::Dev01::FLayout::MakePlayground();
    TMap<FIntPoint, int32> Tiles;
    FString Error;
    if (!Layout.BuildTiles(Tiles, Error))
    {
        UE_LOG(LogKTC, Error, TEXT("DEV01 layout: %s"), *Error);
        return;
    }

    // Widths alternate: 8, 11, 8, 11 metres at the baseline. Neighbouring
    // centres are always (8 + 11)/2 = 9.5 m apart, also for negative indices.
    const float Step = PitchCm() / 4;
    const float Hall = HallSizeM() * 100;
    const float Wing = (RoomSize * 100 - Hall) / 2;
    const float High = RoomHeight * 100;
    const float Low = HallHeightCm();
    auto Width = [Hall,Wing](int32 I) { return I % 2 == 0 ? Hall : Wing; };
    // With a 10 m room and 10 m hall the outer strips collapse to zero.
    const int32 Stride = Wing > 0 ? 1 : 2;
    for (const auto& Tile : Tiles)
    {
        const FIntPoint P = Tile.Key;
        const int32 Id = Tile.Value;
        const float X = Width(P.X);
        const float Y = Width(P.Y);
        if (X <= 0 || Y <= 0) continue;
        const FVector Center(P.X*Step,P.Y*Step,0);
        const float H = Id ? High : Low;
        UMaterialInterface* Stripe = Id % 2 ? Blue.Get() : Orange.Get();

        Box(Center + FVector(0,0,-10),{X,Y,20},Id ? Floor.Get() : Ink.Get());
        Box(Center + FVector(0,0,H+10),{X,Y,20},Wall);
        if (!Id)
        {
            Light(Center+FVector(0,0,H-55),FVector2D(Hall,H).Size(),3.f);
            const bool bAlongX = P.X % 4 != 0;
            for (float Sign : {-1.f,1.f})
            {
                const float D = Sign*(Hall/2-8);
                Box(Center+FVector(bAlongX ? D : 0,bAlongX ? 0 : D,0.5),
                    bAlongX ? FVector(10,Hall,1) : FVector(Hall,10,1),Wall,false);
            }
        }

        // All four sides use the same local +X wall builder. Only the higher
        // tile builds a step in the ceiling. Equal neighbours are fully open.
        auto Edge = [&](FIntPoint Direction, float Yaw)
        {
            const int32* Neighbor = Tiles.Find(P + Direction*Stride);
            const float Base = Neighbor ? (*Neighbor ? High : Low) : 0;
            if (Base >= H) return;
            const bool bX = Direction.X != 0;
            const float Outer = (bX ? X : Y) / 2;
            const float Length = bX ? Y : X;
            const FRotator Rotation(0,Yaw,0);
            auto Local = [&](double Offset, double Z)
            {
                return Center + Rotation.RotateVector(FVector(Outer+Offset,0,Z));
            };
            // Size is in the wall's frame: X is thickness and Y runs along the edge.
            // Rotate the mesh as well as the offset, including all attached trim.
            auto WallPart = [&](double Offset, double Z, FVector Size, UMaterialInterface* Material, bool bSolid)
            {
                Box(Local(Offset,Z),Size,Material,bSolid,Yaw);
            };

            // Where ceilings meet, the lower slab already occupies the first 20 cm.
            const float Bottom = Neighbor ? Base+20 : 0;
            WallPart(10,(H+Bottom)/2,{20,Length,H-Bottom},Wall,true);
            if (!Neighbor)
            {
                WallPart(-1,35,{2,Length,70},Ink,false);
                WallPart(-1,78,{2,Length,9},Stripe,false);
            }

            const int32 Across = bX ? P.Y : P.X;
            if (Id && Across % 4 == 0 && H-Bottom >= 150 && Length >= 400)
            {
                const float Z = FMath::Min(H-80,Bottom + (Neighbor ? 105.f : 245.f));
                WallPart(-3,Z,{6,375,126},Ink,false);
                WallPart(-4,Z-59,{8,375,8},Stripe,false);
                Label(Local(-7,Z+3),Yaw+180,66,FString::Printf(TEXT("ROOM  %02d"),Id));
            }
        };
        Edge({1,0},0);
        Edge({0,1},90);
        Edge({-1,0},180);
        Edge({0,-1},-90);
    }

    for (const auto& Room : Layout.Rooms)
    {
        for (FIntPoint Cell : Room.Cells)
        {
            DressCell(FVector(Cell.X*PitchCm(),Cell.Y*PitchCm(),0),Room.Id,Cell == Room.Cells[0]);
        }
    }
}

void AKTCLayoutCourse::DressCell(FVector Center, int32 RoomId, bool bLandmark)
{
    const float Half = RoomSize * 50;
    const float H = RoomHeight * 100;
    UMaterialInterface* Accent = RoomId % 2 ? Blue.Get() : Orange.Get();
    const float Radius = FVector2D(Half*1.42f,H-65).Size();
    for (float X : {-0.52f,0.52f})
    {
        for (float Y : {-0.52f,0.52f})
        {
            const FVector Ceiling = Center + FVector(X*Half,Y*Half,H);
            Light(Ceiling-FVector(0,0,65),Radius,3.f);
            Box(Ceiling-FVector(0,0,3),{Half*0.62,32,6},Ink,false);
            Box(Ceiling-FVector(0,0,7),{Half*0.60,18,2},Wall,false);
        }
    }

    // Leave the axial routes open. The first cell of each room gets a different
    // silhouette. Covers can be removed without changing the floor plan.
    if (!bShowCover || !bLandmark) return;
    const float U = FMath::Min(Half/1500.f,1.f);
    auto Block = [&](float X, float Y, float W, float D, float Height)
    {
        const FVector Base = Center + FVector(X*U,Y*U,0);
        const float Z = FMath::Min(Height,H-20);
        Box(Base+FVector(0,0,Z/2),{W*U,D*U,Z},Ink);
        Box(Base+FVector(0,0,Z-20),{W*U+2,D*U+2,24},Accent,false);
        Box(Base+FVector(0,0,Z+1),{W*U,D*U,2},Wall,false);
    };
    switch (RoomId)
    {
    case 1: Block(650,-660,190,190,200); break;
    case 2: Block(530,650,160,540,125); break;
    case 3: Block(-600,-650,180,180,150); Block(-340,-650,180,180,300); break;
    case 4: Block(950,690,210,210,475); Block(950,-690,210,210,475); break;
    case 5: Block(-630,710,530,180,220); break;
    case 6: Block(630,-630,360,360,120); break;
    case 7: Block(660,460,520,160,220); Block(480,720,160,360,220); break;
    case 8: Block(820,820,320,320,600); Block(820,-820,320,320,600); break;
    }
}
