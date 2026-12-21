#include "KTCScaleCharacter.h"
#include "KTCScaleCourse.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    const FKey GearKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven };
    constexpr float SpeedMps[] = { 8, 1.5f, 2, 3, 4, 5, 6 };
    static_assert(UE_ARRAY_COUNT(GearKeys) == UE_ARRAY_COUNT(SpeedMps));
}

AKTCScaleCharacter::AKTCScaleCharacter()
{
    GetCapsuleComponent()->InitCapsuleSize(34, 96);
    GetCharacterMovement()->MaxWalkSpeed = SpeedMps[Gear - 1] * 100;
    bUseControllerRotationYaw = true;

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    Camera->SetupAttachment(GetCapsuleComponent());
    Camera->bUsePawnControlRotation = true;
    Camera->FieldOfView = 90;

    Keyboard = ConstructorHelpers::FObjectFinder<UInputMappingContext>(TEXT("/Game/Input/IMC_Default")).Object;
    Mouse = ConstructorHelpers::FObjectFinder<UInputMappingContext>(TEXT("/Game/Input/IMC_MouseLook")).Object;
    MoveAction = ConstructorHelpers::FObjectFinder<UInputAction>(TEXT("/Game/Input/Actions/IA_Move")).Object;
    LookAction = ConstructorHelpers::FObjectFinder<UInputAction>(TEXT("/Game/Input/Actions/IA_MouseLook")).Object;
}

void AKTCScaleCharacter::BeginPlay()
{
    Super::BeginPlay();
    Course = Cast<AKTCScaleCourse>(UGameplayStatics::GetActorOfClass(this, AKTCScaleCourse::StaticClass()));
    if (ensure(Course))
    {
        // Walking maintains a small gap between capsule and floor.
        const float Gap = (UCharacterMovementComponent::MIN_FLOOR_DIST + UCharacterMovementComponent::MAX_FLOOR_DIST) / 2;
        Camera->SetRelativeLocation(FVector(0, 0, Course->EyeHeight * 100 - GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - Gap));
    }
}

void AKTCScaleCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    auto* PC = CastChecked<APlayerController>(Controller);
    auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
    if (!ensure(Subsystem && Keyboard && Mouse && MoveAction && LookAction)) return;
    Subsystem->AddMappingContext(Keyboard, 0);
    Subsystem->AddMappingContext(Mouse, 0);
    auto* Enhanced = CastChecked<UEnhancedInputComponent>(Input);
    Enhanced->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AKTCScaleCharacter::Move);
    Enhanced->BindAction(LookAction, ETriggerEvent::Triggered, this, &AKTCScaleCharacter::Look);
    for (const FKey& Key : GearKeys)
    {
        Input->BindKey(Key, IE_Pressed, this, &AKTCScaleCharacter::SelectSpeed);
    }
    Input->BindKey(EKeys::R, IE_Pressed, this, &AKTCScaleCharacter::ResetToStart);
}

void AKTCScaleCharacter::Move(const FInputActionValue& Value)
{
    const FVector2D Axis = Value.Get<FVector2D>();
    AddMovementInput(GetActorForwardVector(), Axis.Y);
    AddMovementInput(GetActorRightVector(), Axis.X);
}

void AKTCScaleCharacter::Look(const FInputActionValue& Value)
{
    const FVector2D Axis = Value.Get<FVector2D>();
    AddControllerYawInput(Axis.X);
    AddControllerPitchInput(Axis.Y);
}

void AKTCScaleCharacter::SelectSpeed(FKey Key)
{
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(GearKeys); ++Index)
    {
        if (Key != GearKeys[Index] || Gear == Index + 1) continue;
        if (Course && Course->State == EScaleRun::Timing) Course->bMixedSpeed = true;
        Gear = Index + 1;
        GetCharacterMovement()->MaxWalkSpeed = SpeedMps[Index] * 100;
        return;
    }
}

void AKTCScaleCharacter::ResetToStart()
{
    if (Course) Course->ResetRun(*this);
}
