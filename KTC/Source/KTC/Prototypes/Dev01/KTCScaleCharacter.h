#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "KTCScaleCharacter.generated.h"

class AKTCScaleCourse;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

UCLASS()
class AKTCScaleCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AKTCScaleCharacter();
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    int32 Gear = 1; // SpeedMps[0] is the 8 m/s playtest baseline.
    UPROPERTY() TObjectPtr<AKTCScaleCourse> Course;

private:
    UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<UInputAction> MoveAction;
    UPROPERTY() TObjectPtr<UInputAction> LookAction;
    UPROPERTY() TObjectPtr<UInputMappingContext> Keyboard;
    UPROPERTY() TObjectPtr<UInputMappingContext> Mouse;
    void Move(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);
    void SelectSpeed(FKey Key);
    void ResetToStart();
};
