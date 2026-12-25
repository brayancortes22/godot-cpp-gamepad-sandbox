#include "AuroraGamepadController.h"

#include "AuroraStickMath.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/ForceFeedbackEffect.h"
#include "GameFramework/Pawn.h"
#include "InputMappingContext.h"

AAuroraGamepadController::AAuroraGamepadController()
{
    PrimaryActorTick.bCanEverTick = true;
}

void AAuroraGamepadController::BeginPlay()
{
    Super::BeginPlay();
    AddMappingContexts();
}

void AAuroraGamepadController::EndPlay(const EEndPlayReason::Type Reason)
{
    RemoveMappingContexts();
    ResetGamepadInput();
    Super::EndPlay(Reason);
}

void AAuroraGamepadController::OnUnPossess()
{
    ResetGamepadInput();
    Super::OnUnPossess();
}

void AAuroraGamepadController::AddMappingContexts()
{
    if (!IsLocalController()) return;
    ULocalPlayer* LP = GetLocalPlayer();
    if (!LP) return;
    auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LP);
    if (!Subsystem) return;

    if (MappingContext && !bContextAdded)
    {
        Subsystem->AddMappingContext(MappingContext, MappingPriority);
        bContextAdded = true;
    }
    if (KeyboardMappingContext && !bKeyboardContextAdded)
    {
        Subsystem->AddMappingContext(KeyboardMappingContext, KeyboardMappingPriority);
        bKeyboardContextAdded = true;
    }
}

void AAuroraGamepadController::RemoveMappingContexts()
{
    ULocalPlayer* LP = GetLocalPlayer();
    if (!LP)
    {
        bContextAdded = false;
        bKeyboardContextAdded = false;
        return;
    }
    if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LP))
    {
        if (bContextAdded && MappingContext)
        {
            Subsystem->RemoveMappingContext(MappingContext);
        }
        if (bKeyboardContextAdded && KeyboardMappingContext)
        {
            Subsystem->RemoveMappingContext(KeyboardMappingContext);
        }
    }
    bContextAdded = false;
    bKeyboardContextAdded = false;
}

#if ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 1)
bool AAuroraGamepadController::InputKey(const FInputKeyEventArgs& Params)
{
    if (Params.IsGamepad())
    {
        SetActiveDeviceMode(EAuroraInputDeviceMode::Gamepad);
    }
    else if (Params.Key.IsValid())
    {
        SetActiveDeviceMode(EAuroraInputDeviceMode::KeyboardMouse);
    }
    return Super::InputKey(Params);
}
#else
bool AAuroraGamepadController::InputKey(FKey Key, EInputEvent EventType, float AmountDepressed, bool bGamepad)
{
    SetActiveDeviceMode(bGamepad ? EAuroraInputDeviceMode::Gamepad : EAuroraInputDeviceMode::KeyboardMouse);
    return Super::InputKey(Key, EventType, AmountDepressed, bGamepad);
}
#endif

void AAuroraGamepadController::SetActiveDeviceMode(EAuroraInputDeviceMode NewMode)
{
    if (ActiveDeviceMode == NewMode) return;
    ActiveDeviceMode = NewMode;
    OnInputDeviceChanged.Broadcast(NewMode);
}

FVector2D AAuroraGamepadController::ShapeStick(FVector2D Raw, float DeadZone, float Exponent, float OuterDeadZone)
{
    const auto Out = AuroraStickMath::ShapeStick2D(Raw.X, Raw.Y, DeadZone, OuterDeadZone, Exponent);
    return FVector2D(Out.X, Out.Y);
}

void AAuroraGamepadController::ResetGamepadInput()
{
    MoveInput = FVector2D::ZeroVector;
    LookInput = FVector2D::ZeroVector;
    SmoothedLook = FVector2D::ZeroVector;
}

void AAuroraGamepadController::SetGamepadProfile(const FAuroraGamepadProfile& NewProfile)
{
    Profile = NewProfile;
    ResetGamepadInput();
}

void AAuroraGamepadController::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!IsLocalController() || DeltaSeconds <= 0.0f || IsPaused()) return;

    if (APawn* ControlledPawn = GetPawn())
    {
        const FRotator YawRot(0.0f, GetControlRotation().Yaw, 0.0f);
        ControlledPawn->AddMovementInput(FRotationMatrix(YawRot).GetUnitAxis(EAxis::X), MoveInput.Y);
        ControlledPawn->AddMovementInput(FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y), MoveInput.X);
    }

    const float Alpha = AuroraStickMath::ComputeSmoothingAlpha(Profile.SmoothingSpeed, DeltaSeconds);
    SmoothedLook = FMath::Lerp(SmoothedLook, LookInput, Alpha);

    const float Degrees = FMath::Max(0.0f, Profile.LookDegreesPerSecond) * DeltaSeconds;
    AddYawInput(SmoothedLook.X * Degrees);
    AddPitchInput(SmoothedLook.Y * Degrees * (Profile.bInvertPitch ? -1.0f : 1.0f));
}

void AAuroraGamepadController::PlayGamepadFeedback(UForceFeedbackEffect* Effect, float Intensity)
{
    if (!IsLocalController() || !Effect || ActiveDeviceMode != EAuroraInputDeviceMode::Gamepad) return;

    // Fix for UE5: FForceFeedbackParameters does not have IntensityMultiplier; scale via APlayerController::ForceFeedbackScale.
    ForceFeedbackScale = FMath::Clamp(Intensity * Profile.FeedbackScale, 0.0f, 1.0f);
    FForceFeedbackParameters Params;
    Params.Tag = FName(TEXT("Aurora_Gamepad"));
    Params.bLooping = false;
    Params.bIgnoreTimeDilation = true;
    ClientPlayForceFeedback(Effect, Params);
}

void AAuroraGamepadController::PlayDynamicGamepadRumble(EAuroraRumblePreset Preset)
{
    const auto Spec = AuroraStickMath::ResolveRumblePreset(static_cast<uint8>(Preset), Profile.FeedbackScale);
    PlayCustomGamepadRumble(Spec.LowFreq, Spec.HighFreq, Spec.DurationSec);
}

void AAuroraGamepadController::PlayCustomGamepadRumble(float LowFreqMotor, float HighFreqMotor, float DurationSeconds)
{
    if (!IsLocalController() || DurationSeconds <= 0.0f || ActiveDeviceMode != EAuroraInputDeviceMode::Gamepad) return;

    const float Low = FMath::Clamp(LowFreqMotor, 0.0f, 1.0f);
    const float High = FMath::Clamp(HighFreqMotor, 0.0f, 1.0f);
    if (Low > 0.0f)
    {
        PlayDynamicForceFeedback(Low, DurationSeconds, true, false, false, false);
    }
    if (High > 0.0f)
    {
        PlayDynamicForceFeedback(High, DurationSeconds, false, false, false, true);
    }
}
