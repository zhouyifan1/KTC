#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KTCScaleCourse.generated.h"

class UChildActorComponent;
class UMaterialInterface;
class AKTCScaleCharacter;

enum class EScaleRun { Ready, Timing, Finished };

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
    float RoomSize = 25;

    UPROPERTY(EditAnywhere, Category="Scale", meta=(ClampMin=2, ClampMax=15))
    float HallLength = 5;

    UPROPERTY(EditAnywhere, Category="Scale", meta=(ClampMin=2, ClampMax=9))
    float HallWidth = 5;

    UPROPERTY(EditAnywhere, Category="Scale", meta=(ClampMin=3, ClampMax=8))
    float RoomHeight = 4;

    UPROPERTY(EditAnywhere, Category="Scale", meta=(ClampMin=2.5, ClampMax=8))
    float HallHeight = 3;

    UPROPERTY(EditAnywhere, Category="Scale", meta=(ClampMin=1, ClampMax=9))
    float DoorWidth = 2.4f;

    UPROPERTY(EditAnywhere, Category="Scale", meta=(ClampMin=2.1, ClampMax=8))
    float DoorHeight = 2.6f;

    UPROPERTY(EditAnywhere, Category="Scale", meta=(ClampMin=1.0, ClampMax=1.88))
    float EyeHeight = 1.75f;

    UPROPERTY(EditAnywhere, Category="Scale")
    bool bAddTurn = false;

    float PitchCm() const { return 100 * (RoomSize + HallLength); }
    FVector SpawnLocation() const;
    void ResetRun(AKTCScaleCharacter& Runner);
    EScaleRun State = EScaleRun::Ready;
    double Elapsed = 0;
    bool bMixedSpeed = false;

private:
    UPROPERTY(VisibleAnywhere) TObjectPtr<UChildActorComponent> Start;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UMaterialInterface> Wall;
    UPROPERTY() TObjectPtr<UMaterialInterface> Floor;
    UPROPERTY() TObjectPtr<UMaterialInterface> Ink;
    UPROPERTY() TObjectPtr<UMaterialInterface> Blue;
    UPROPERTY() TObjectPtr<UMaterialInterface> Orange;

    double LastX = 0;
    bool bHasSample = false;
    void BuildRoom(FVector Center, int32 Number, bool bExitX, bool bEnterX, bool bExitY, bool bEnterY);
    void BuildHall(FVector Origin, float Yaw);
    void Box(FVector Center, FVector Size, UMaterialInterface* Material, bool bSolid = true, float Yaw = 0);
    void Label(FVector Center, float Yaw, float Height, const FString& Text);
    void Light(FVector Position, float Radius, float Intensity);
};
