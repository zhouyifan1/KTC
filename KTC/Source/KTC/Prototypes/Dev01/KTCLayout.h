#pragma once

#include "CoreMinimal.h"

// Pure layout data. No world, actor or per-team knowledge is required.
namespace KTC::Dev01
{
    struct FRoom
    {
        int32 Id;
        TArray<FIntPoint> Cells;
    };

    struct FConnection
    {
        FIntPoint A;
        FIntPoint B;
    };

    struct FLayout
    {
        TArray<FRoom> Rooms;
        TArray<FConnection> Connections;

        static FLayout MakePlayground();

        // Construction tiles: positive = room ID, zero = hall, absent = void.
        // Each logical cell has its central tile at 4 * Cell.
        bool BuildTiles(TMap<FIntPoint, int32>& Tiles, FString& Error) const;
    };
}
