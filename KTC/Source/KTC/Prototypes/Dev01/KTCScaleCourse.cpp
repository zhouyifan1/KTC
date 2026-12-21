#include "KTCScaleCourse.h"
#include "KTCScaleCharacter.h"
#include "KTC.h"
#include "Components/ChildActorComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    // UE removes these components when construction runs again.
    template<class T>
    T* Part(AActor* Owner, FVector Location, float Yaw = 0)
    {
        auto* Component = NewObject<T>(Owner);
        Component->CreationMethod = EComponentCreationMethod::UserConstructionScript;
        Component->SetupAttachment(Owner->GetRootComponent());
        Component->SetRelativeLocationAndRotation(Location, FRotator(0, Yaw, 0));
        return Component;
    }
}

AKTCScaleCourse::AKTCScaleCourse()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Origin"));
    // APlayerStart has a static capsule. Its entire parent chain must be static.
    RootComponent->SetMobility(EComponentMobility::Static);
    Start = CreateDefaultSubobject<UChildActorComponent>(TEXT("Spawn"));
    Start->SetMobility(EComponentMobility::Static);
    Start->SetupAttachment(RootComponent);
    Start->SetChildActorClass(APlayerStart::StaticClass());

    Cube = ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Engine/BasicShapes/Cube")).Object;
    Wall = ConstructorHelpers::FObjectFinder<UMaterialInterface>(TEXT("/Game/KTC/Dev01/MI_ScaleWall")).Object;
    Floor = ConstructorHelpers::FObjectFinder<UMaterialInterface>(TEXT("/Game/KTC/Dev01/MI_ScaleFloor")).Object;
    Ink = ConstructorHelpers::FObjectFinder<UMaterialInterface>(TEXT("/Game/KTC/Dev01/MI_ScaleInk")).Object;
    Blue = ConstructorHelpers::FObjectFinder<UMaterialInterface>(TEXT("/Game/KTC/Dev01/MI_ScaleStart")).Object;
    Orange = ConstructorHelpers::FObjectFinder<UMaterialInterface>(TEXT("/Game/KTC/Dev01/MI_ScaleFinish")).Object;
}

void AKTCScaleCourse::Box(FVector Center, FVector Size, UMaterialInterface* Material, bool bSolid, float Yaw)
{
    if (Size.GetMin() <= 0) return;
    auto* Mesh = Part<UStaticMeshComponent>(this, Center, Yaw);
    Mesh->SetStaticMesh(Cube);
    Mesh->SetRelativeScale3D(Size / 100);
    Mesh->SetMaterial(0, Material);
    Mesh->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision"));
    Mesh->SetCastShadow(false);
    Mesh->RegisterComponent();
}

void AKTCScaleCourse::Label(FVector Center, float Yaw, float Height, const FString& Text)
{
    auto* Sign = Part<UTextRenderComponent>(this, Center, Yaw);
    Sign->SetHorizontalAlignment(EHTA_Center);
    Sign->SetVerticalAlignment(EVRTA_TextCenter);
    Sign->SetWorldSize(Height);
    Sign->SetText(FText::FromString(Text));
    Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sign->RegisterComponent();
}

void AKTCScaleCourse::Light(FVector Position, float Radius, float Intensity)
{
    auto* Lamp = Part<UPointLightComponent>(this, Position);
    Lamp->SetCastShadows(false);
    Lamp->SetUseInverseSquaredFalloff(false);
    Lamp->SetLightFalloffExponent(2);
    Lamp->SetIntensity(Intensity);
    Lamp->SetAttenuationRadius(Radius);
    Lamp->RegisterComponent();
}

FVector AKTCScaleCourse::SpawnLocation() const
{
    return Start->GetComponentLocation();
}

float AKTCScaleCourse::HallSizeM() const
{
    switch (HallPreset)
    {
    case EKTCHallPreset::Medium: return 8.f;
    case EKTCHallPreset::Large:  return 10.f;
    default:                     return 5.f;
    }
}

void AKTCScaleCourse::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Start->SetRelativeLocation(FVector(-RoomSize * 25, 0, 100));
    BuildLayout();
}

void AKTCScaleCourse::BuildLayout()
{
    const float Pitch = PitchCm();
    BuildRoom(FVector::ZeroVector, 1, true, false, false, false);
    BuildHall(FVector::ZeroVector, 0);
    BuildRoom(FVector(Pitch,0,0), 2, false, true, bAddTurn, false);
    if (bAddTurn)
    {
        BuildHall(FVector(Pitch,0,0), 90);
        BuildRoom(FVector(Pitch,Pitch,0), 3, false, false, false, true);
    }
}

void AKTCScaleCourse::BuildRoom(FVector Center, int32 Number, bool bExitX, bool bEnterX, bool bExitY, bool bEnterY)
{
    const float Half = RoomSize * 50;
    const float H = RoomHeight * 100;
    const float Open = HallSizeM() * 100;
    const float Top = HallHeightCm();
    UMaterialInterface* Accent = Number == 1 ? Blue.Get() : Orange.Get();
    Box(Center + FVector(0,0,-10), FVector(2*Half,2*Half,20), Floor);
    Box(Center + FVector(0,0,H+10), FVector(2*Half,2*Half,20), Wall);

    // Each wall is built in local +X, then rotated to its side of the room.
    auto Side = [&](float Yaw, bool bConnected)
    {
        const FRotator Rotation(0,Yaw,0);
        auto Place = [&](FVector P, FVector Size, UMaterialInterface* Mat, bool bSolid = false)
        {
            Box(Center + Rotation.RotateVector(P), Size, Mat, bSolid, Yaw);
        };
        const float Gap = bConnected ? Open : 0;
        const float Span = Half - Gap/2;
        for (float Sign : {-1.f, 1.f})
        {
            const float Y = Sign * (Gap + Span)/2;
            Place({Half+10,Y,H/2}, {20,Span,H}, Wall, true);
            Place({Half-1,Y,30}, {2,Span,60}, Ink);
            Place({Half-1,Y,67}, {2,Span,8}, Accent);
        }
        // The hall ceiling runs all the way to the room. Close only the space above it.
        if (bConnected && H > Top + 20)
        {
            Place({Half+10,0,(H+Top+20)/2}, {20,Open,H-Top-20}, Wall, true);
        }
        if (Span < 110) return; // Do not hang signs or rulers across a wide opening.
        const float Offset = bConnected ? (Half+Open/2)/2 : 0;
        const float SignWidth = FMath::Min(380.f, Span * 0.82f);
        const float SignZ = FMath::Min(285.f, H*0.54f);
        Place({Half-2,Offset,SignZ}, {4,SignWidth,110}, Ink);
        Label(Center + Rotation.RotateVector({Half-5,Offset,SignZ}), Yaw+180,
              FMath::Min(64.f, SignWidth/5), FString::Printf(TEXT("ROOM  0%d"),Number));
        // A two metre reference with 50 cm divisions, outside the opening.
        const float RulerY = -(Half + Gap/2)/2;
        for (int32 I=0; I<4; ++I)
        {
            Place({Half-3,RulerY,25.+I*50}, {6,24,50}, I%2 ? Accent : Ink.Get());
        }
        Place({Half-3,RulerY,220},{6,105,34},Ink);
        Label(Center+Rotation.RotateVector({Half-7,RulerY,220}),Yaw+180,25,TEXT("2 m"));
    };
    Side(0,bExitX);
    Side(180,bEnterX);
    Side(90,bExitY);
    Side(-90,bEnterY);

    // Include the vertical distance so tall rooms still receive light at floor level.
    const float LightRadius = FVector2D(Half*1.36f,H-65).Size();
    for (float X : {-0.52f,0.52f})
    {
        for (float Y : {-0.52f,0.52f})
        {
            Light(Center+FVector(X*Half,Y*Half,H-65),LightRadius,3.1f);
            Box(Center+FVector(X*Half,Y*Half,H-3),{Half*0.64,28,6},Ink,false);
            Box(Center+FVector(X*Half,Y*Half,H-7),{Half*0.62,20,2},Wall,false);
        }
    }

    // One-metre ticks. The full-width line is the timing plane.
    for (int32 I=1; I*100 < Half-1; ++I)
    {
        for (float Sign : {-1.f,1.f})
        {
            Box(Center+FVector(Sign*I*100,0,0.5),{4,I%5 ? 35. : 95.,1},Wall,false);
        }
    }
    Box(Center+FVector(0,0,0.75),{16,Half*2,1.5},Accent,false);
    for (float Sign : {-1.f,1.f})
    {
        if (Sign > 0 ? !bExitY : !bEnterY)
            Box(Center+FVector(0,Sign*(Half-5),H/2),{18,8,H},Accent,false);
    }
}

void AKTCScaleCourse::BuildHall(FVector Origin, float Yaw)
{
    const float Size = HallSizeM() * 100;
    const float H = HallHeightCm();
    const FRotator Rotation(0,Yaw,0);
    const FVector Center = Origin + Rotation.RotateVector({PitchCm()/2,0,0});
    auto Place = [&](FVector P, FVector Size, UMaterialInterface* Mat, bool bSolid = true)
    {
        Box(Center + Rotation.RotateVector(P),Size,Mat,bSolid,Yaw);
    };
    Place({0,0,-10},{Size,Size,20},Floor);
    Place({0,0,H+10},{Size,Size,20},Wall);
    // Room wall returns already cover 20 cm at each end unless the hall spans the room.
    const float SideLength = RoomSize > HallSizeM() ? Size - 40 : Size;
    for (float Sign : {-1.f,1.f})
    {
        Place({0,Sign*(Size/2+10),H/2},{SideLength,20,H},Wall);
        Place({0,Sign*(Size/2-1),110},{SideLength,2,20},Ink,false);
        Place({Sign*(Size/2-5),0,0.6},{10,Size,1.2},Wall,false);
    }
    const float LightRadius = FVector2D(FMath::Max(600.f,Size),H-50).Size();
    Light(Center+FVector(0,0,H-50),LightRadius,3.f);
}

void AKTCScaleCourse::ResetRun(AKTCScaleCharacter& Runner)
{
    Runner.GetCharacterMovement()->StopMovementImmediately();
    Runner.SetActorLocationAndRotation(SpawnLocation(),GetActorRotation(),false,nullptr,ETeleportType::TeleportPhysics);
    Runner.GetController()->SetControlRotation(GetActorRotation());
    State = EScaleRun::Ready;
    bHasSample = bMixedSpeed = false;
    Elapsed = 0;
}

void AKTCScaleCourse::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const auto* Runner = Cast<AKTCScaleCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
    if (!Runner || State == EScaleRun::Finished) return;
    const FVector Local = GetActorTransform().InverseTransformPosition(Runner->GetActorLocation());
    const double X = Local.X;
    const double Previous = bHasSample ? LastX : X;
    LastX = X;
    bHasSample = true;
    if (FMath::Abs(Local.Y) > RoomSize*50) return;

    // Count only the part of each boundary frame inside the course.
    if (State == EScaleRun::Ready && Previous < 0 && X >= 0)
    {
        State = EScaleRun::Timing;
        Elapsed = DeltaSeconds * Previous / (X - Previous);
    }
    if (State != EScaleRun::Timing) return;
    Elapsed += DeltaSeconds;
    if (Previous < PitchCm() && X >= PitchCm())
    {
        Elapsed -= DeltaSeconds * (X - PitchCm()) / (X - Previous);
        State = EScaleRun::Finished;
        UE_LOG(LogKTC,Display,TEXT("DEV01 finish gear=%d mixed=%d distance=%.2fm time=%.5fs"),
            Runner->Gear,bMixedSpeed,PitchCm()/100,Elapsed);
    }
}
