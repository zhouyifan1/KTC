#pragma once

#include "CoreMinimal.h"
#include "KTCScaleCourse.h"
#include "KTCLayoutCourse.generated.h"

// A free-walk layout with the same input, dimensions, spawn and reset as the timing course.
UCLASS(HideCategories=(Route))
class AKTCLayoutCourse : public AKTCScaleCourse
{
    GENERATED_BODY()

public:
    AKTCLayoutCourse();
    virtual bool UsesTimingLines() const override { return false; }

    UPROPERTY(EditAnywhere, Category="Scale")
    bool bShowCover = true;

protected:
    virtual void BuildLayout() override;

private:
    void DressCell(FVector Center, int32 RoomId, bool bLandmark);
};
