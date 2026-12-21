#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KTCScaleCourse.generated.h"

class UChildActorComponent;
class UMaterialInterface;
class AKTCScaleCharacter;

enum class EScaleRun { Ready, Timing, Finished };

UENUM(BlueprintType)
enum class EKTCHallPreset : uint8
{
    Small  UMETA(DisplayName="5 x 5 m"),
    Medium UMETA(DisplayName="8 x 8 m"),
    Large  UMETA(DisplayName="10 x 10 m")
};

UCLASS()
class AKTCScaleCourse : public AActor
{
    GENERATED_BODY()

public:
    AKTCScaleCourse();
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void Tick(float DeltaSeconds) override;

    // All design dimensions are in metres. UE transforms use centimetres.
    UPROPERTY(EditAnywhere, Category="Scale", meta=(ClampMin=10, ClampMax=40))
    float RoomSize = 30;

    UPROPERTY(EditAnywhere, Category="Scale")
    EKTCHallPreset HallPreset = EKTCHallPreset::Medium;

    UPROPERTY(EditAnywhere, Category="Scale", meta=(ClampMin=3, ClampMax=16))
    float RoomHeight = 10;

    UPROPERTY(EditAnywhere, Category="Scale", meta=(ClampMin=2.5, ClampMax=16))
    float HallHeight = 6;

    UPROPERTY(EditAnywhere, Category="Scale", meta=(ClampMin=1.0, ClampMax=1.88))
    float EyeHeight = 1.75f;

    UPROPERTY(EditAnywhere, Category="Route")
    bool bAddTurn = false;

    virtual bool UsesTimingLines() const { return true; }
    float HallSizeM() const;
    float PitchCm() const { return 100 * (RoomSize + HallSizeM()); }
    FVector SpawnLocation() const;
    void ResetRun(AKTCScaleCharacter& Runner);
    EScaleRun State = EScaleRun::Ready;
    double Elapsed = 0;
    bool bMixedSpeed = false;

private:
    UPROPERTY(VisibleAnywhere) TObjectPtr<UChildActorComponent> Start;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    double LastX = 0;
    bool bHasSample = false;
    void BuildRoom(FVector Center, int32 Number, bool bExitX, bool bEnterX, bool bExitY, bool bEnterY);
    void BuildHall(FVector Origin, float Yaw);

protected:
    virtual void BuildLayout();
    UPROPERTY() TObjectPtr<UMaterialInterface> Wall;
    UPROPERTY() TObjectPtr<UMaterialInterface> Floor;
    UPROPERTY() TObjectPtr<UMaterialInterface> Ink;
    UPROPERTY() TObjectPtr<UMaterialInterface> Blue;
    UPROPERTY() TObjectPtr<UMaterialInterface> Orange;

    float HallHeightCm() const { return 100 * FMath::Min(RoomHeight, HallHeight); }
    void Box(FVector Center, FVector Size, UMaterialInterface* Material, bool bSolid = true, float Yaw = 0);
    void Label(FVector Center, float Yaw, float Height, const FString& Text);
    void Light(FVector Position, float Radius, float Intensity);
};
