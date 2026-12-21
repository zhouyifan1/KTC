#include "KTCLayout.h"

namespace KTC::Dev01
{
    FLayout FLayout::MakePlayground()
    {
        FLayout Layout;
        Layout.Rooms = {
            {1, {{0,0}}},
            {2, {{1,0}}},
            {3, {{2,0}}},
            {4, {{0,1}, {1,1}}},
            {5, {{2,1}}},
            {6, {{0,2}}},
            {7, {{1,2}, {2,2}, {1,3}}},
            {8, {{3,1}, {4,1}, {3,2}, {4,2}}}
        };
        // List each physical passage once. Adjacent (1,1) and (2,1) stay closed.
        Layout.Connections = {
            {{0,0}, {1,0}}, {{1,0}, {2,0}},
            {{0,0}, {0,1}}, {{1,0}, {1,1}}, {{2,0}, {2,1}},
            {{0,1}, {0,2}}, {{0,2}, {1,2}}, {{2,1}, {2,2}},
            {{2,1}, {3,1}}, {{2,2}, {3,2}}
        };
        return Layout;
    }

    static const FIntPoint East(1,0);
    static const FIntPoint South(0,1);

    // Flood fill by shared edges only. The same algorithm checks a single room
    // on the coarse grid and the whole walkable footprint on the fine grid.
    static int32 CountReachable(const TMap<FIntPoint, int32>& Grid, FIntPoint Start, bool bOneRoom)
    {
        if (!Grid.Contains(Start)) return 0;
        const int32 Id = Grid.FindChecked(Start);
        TSet<FIntPoint> Seen;
        TArray<FIntPoint> Queue = {Start};
        Seen.Add(Start);
        for (int32 I = 0; I < Queue.Num(); ++I)
        {
            for (FIntPoint Delta : {East, South, FIntPoint(-1,0), FIntPoint(0,-1)})
            {
                const FIntPoint Next = Queue[I] + Delta;
                const int32* Found = Grid.Find(Next);
                if (!Found || (bOneRoom && *Found != Id) || Seen.Contains(Next)) continue;
                Seen.Add(Next);
                Queue.Add(Next);
            }
        }
        return Seen.Num();
    }

    bool FLayout::BuildTiles(TMap<FIntPoint, int32>& Tiles, FString& Error) const
    {
        Tiles.Reset();
        Error.Reset();
        TMap<FIntPoint, int32> Owner;
        TSet<int32> Ids;
        for (const FRoom& Room : Rooms)
        {
            if (Room.Id <= 0 || Ids.Contains(Room.Id) || Room.Cells.IsEmpty())
            {
                Error = FString::Printf(TEXT("Invalid, duplicate or empty room %d"), Room.Id);
                return false;
            }
            Ids.Add(Room.Id);
            for (FIntPoint Cell : Room.Cells)
            {
                if (Owner.Contains(Cell))
                {
                    Error = FString::Printf(TEXT("Repeated cell %s"), *Cell.ToString());
                    return false;
                }
                Owner.Add(Cell, Room.Id);
            }
            if (CountReachable(Owner, Room.Cells[0], true) != Room.Cells.Num())
            {
                Error = FString::Printf(TEXT("Room %d is disconnected"), Room.Id);
                return false;
            }
        }
        if (Owner.FindRef(FIntPoint::ZeroValue) != 1)
        {
            Error = TEXT("Spawn cell (0,0) must belong to room 01");
            return false;
        }

        for (const FConnection& Edge : Connections)
        {
            const FIntPoint D = Edge.B - Edge.A;
            const FIntPoint Middle = (Edge.A + Edge.B) * 2;
            if (FMath::Abs(D.X) + FMath::Abs(D.Y) != 1 ||
                !Owner.Contains(Edge.A) || !Owner.Contains(Edge.B) ||
                Owner.FindChecked(Edge.A) == Owner.FindChecked(Edge.B) || Tiles.Contains(Middle))
            {
                Error = FString::Printf(TEXT("Invalid or repeated corridor %s to %s"),
                    *Edge.A.ToString(), *Edge.B.ToString());
                return false;
            }
            Tiles.Add(Middle, 0);
        }

        for (const auto& Pair : Owner)
        {
            const FIntPoint Cell = Pair.Key;
            const int32 Id = Pair.Value;
            const FIntPoint Center = Cell * 4;
            for (int32 X = -1; X <= 1; ++X)
                for (int32 Y = -1; Y <= 1; ++Y)
                    Tiles.Add(Center + FIntPoint(X,Y), Id);

            // Visit only +X and +Y so each same-room bridge is emitted once.
            const bool bEast = Owner.FindRef(Cell + East) == Id;
            const bool bSouth = Owner.FindRef(Cell + South) == Id;
            for (int32 I = -1; I <= 1; ++I)
            {
                if (bEast)  Tiles.Add(Center + FIntPoint(2,I), Id);
                if (bSouth) Tiles.Add(Center + FIntPoint(I,2), Id);
            }
            // A full 2x2 block needs a centre patch. An L keeps its inside corner.
            if (bEast && bSouth && Owner.FindRef(Cell + East + South) == Id)
                Tiles.Add(Center + FIntPoint(2,2), Id);
        }
        if (CountReachable(Tiles, FIntPoint::ZeroValue, false) != Tiles.Num())
        {
            Error = TEXT("A region cannot be reached from room 01");
            return false;
        }
        return true;
    }
}
