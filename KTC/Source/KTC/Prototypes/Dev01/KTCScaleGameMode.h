#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "KTCScaleGameMode.generated.h"

UCLASS()
class AKTCScaleGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AKTCScaleGameMode();
};

UCLASS()
class AKTCScaleHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
