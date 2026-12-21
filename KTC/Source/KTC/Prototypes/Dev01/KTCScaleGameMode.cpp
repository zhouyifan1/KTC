#include "KTCScaleGameMode.h"
#include "KTCScaleCharacter.h"
#include "KTCScaleCourse.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

AKTCScaleGameMode::AKTCScaleGameMode()
{
    DefaultPawnClass = AKTCScaleCharacter::StaticClass();
    HUDClass = AKTCScaleHUD::StaticClass();
}

void AKTCScaleHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* Runner = Cast<AKTCScaleCharacter>(PlayerOwner->GetPawn());
    if (!Runner || !Runner->Course || !Canvas) return;
    const AKTCScaleCourse& Course = *Runner->Course;
    const float S = FMath::Clamp(Canvas->SizeX / 1280.f,0.72f,1.4f);
    const FLinearColor White = FLinearColor::White;
    const FLinearColor Cyan(0.14f,0.84f,1.f);
    const FLinearColor Gold(1,0.48f,0.1f);
    const bool Done = Course.State == EScaleRun::Finished;
    const TCHAR* Status = Done ? TEXT("FINISH") : Course.State == EScaleRun::Timing ? TEXT("TIMING") : TEXT("READY");
    DrawRect({0.01f,0.02f,0.04f,0.84f},20*S,20*S,322*S,132*S);
    DrawRect(Done ? Gold : Cyan,20*S,20*S,4*S,132*S);
    auto Row = [&](float Y,const FString& Text,FLinearColor Color,float Size = 1.f)
    {
        DrawText(Text,Color,36*S,Y*S,GEngine->GetMediumFont(),Size*S);
    };
    if (Course.UsesTimingLines())
    {
        Row(30,FString::Printf(TEXT("HALL %.0f x %.0f m    /    %.1f m    /    %s"),
            Course.HallSizeM(),Course.HallSizeM(),Course.PitchCm()/100,Status),Done ? Gold : Cyan);
        Row(53,FString::Printf(TEXT("%.3f s   %s"),Course.Elapsed,Course.bMixedSpeed ? TEXT("MIXED") : TEXT("")),White,1.55f);
    }
    else
    {
        Row(30,TEXT("DEV01    /    FREE WALK"),Cyan);
        Row(56,FString::Printf(TEXT("ROOM %.1f m    /    HALL %.0f x %.0f m"),
            Course.RoomSize, Course.HallSizeM(), Course.HallSizeM()),White);
    }
    Row(89,FString::Printf(TEXT("[%d]  %.1f m/s     ACTUAL  %.2f m/s"),Runner->Gear,
        Runner->GetCharacterMovement()->MaxWalkSpeed/100,Runner->GetVelocity().Size2D()/100),White);
    Row(120,TEXT("1 - 7   SPEED        R   RESET"),Cyan);
    DrawRect(White,Canvas->SizeX*0.5f-2,Canvas->SizeY*0.5f-2,4,4);
}
