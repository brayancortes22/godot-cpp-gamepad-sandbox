#include "AuroraGamepadController.h"

#include "EnhancedInputComponent.h"
#include "GameFramework/Character.h"
#include "InputAction.h"

void AAuroraGamepadController::SetupInputComponent()
{
    Super::SetupInputComponent();
    auto* Enhanced = Cast<UEnhancedInputComponent>(InputComponent);
    if (!Enhanced) return;

    if (MoveAction)
    {
        Enhanced->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AAuroraGamepadController::OnMove);
        Enhanced->BindAction(MoveAction, ETriggerEvent::Completed, this, &AAuroraGamepadController::ClearMove);
        Enhanced->BindAction(MoveAction, ETriggerEvent::Canceled, this, &AAuroraGamepadController::ClearMove);
    }
    if (LookAction)
    {
        Enhanced->BindAction(LookAction, ETriggerEvent::Triggered, this, &AAuroraGamepadController::OnLook);
        Enhanced->BindAction(LookAction, ETriggerEvent::Completed, this, &AAuroraGamepadController::ClearLook);
        Enhanced->BindAction(LookAction, ETriggerEvent::Canceled, this, &AAuroraGamepadController::ClearLook);
    }

    if (Actions.JumpAction)
    {
        Enhanced->BindAction(Actions.JumpAction, ETriggerEvent::Started, this, &AAuroraGamepadController::HandleJumpStart);
        Enhanced->BindAction(Actions.JumpAction, ETriggerEvent::Completed, this, &AAuroraGamepadController::HandleJumpStop);
    }
    if (Actions.DashAction)
        Enhanced->BindAction(Actions.DashAction, ETriggerEvent::Started, this, &AAuroraGamepadController::HandleDash);
    if (Actions.MeleeAction)
        Enhanced->BindAction(Actions.MeleeAction, ETriggerEvent::Started, this, &AAuroraGamepadController::HandleMelee);
    if (Actions.ScanPulseAction)
        Enhanced->BindAction(Actions.ScanPulseAction, ETriggerEvent::Started, this, &AAuroraGamepadController::HandleScanPulse);
    if (Actions.ShieldAction)
    {
        Enhanced->BindAction(Actions.ShieldAction, ETriggerEvent::Started, this, &AAuroraGamepadController::HandleShieldStart);
        Enhanced->BindAction(Actions.ShieldAction, ETriggerEvent::Completed, this, &AAuroraGamepadController::HandleShieldStop);
        Enhanced->BindAction(Actions.ShieldAction, ETriggerEvent::Canceled, this, &AAuroraGamepadController::HandleShieldStop);
    }
    if (Actions.FireAction)
        Enhanced->BindAction(Actions.FireAction, ETriggerEvent::Started, this, &AAuroraGamepadController::HandleFire);
    if (Actions.AimAction)
    {
        Enhanced->BindAction(Actions.AimAction, ETriggerEvent::Started, this, &AAuroraGamepadController::HandleAimStart);
        Enhanced->BindAction(Actions.AimAction, ETriggerEvent::Completed, this, &AAuroraGamepadController::HandleAimStop);
    }
    if (Actions.SprintAction)
    {
        Enhanced->BindAction(Actions.SprintAction, ETriggerEvent::Started, this, &AAuroraGamepadController::HandleSprintStart);
        Enhanced->BindAction(Actions.SprintAction, ETriggerEvent::Completed, this, &AAuroraGamepadController::HandleSprintStop);
    }
    if (Actions.ToggleMapAction)
        Enhanced->BindAction(Actions.ToggleMapAction, ETriggerEvent::Started, this, &AAuroraGamepadController::HandleToggleMap);
    if (Actions.TogglePauseAction)
        Enhanced->BindAction(Actions.TogglePauseAction, ETriggerEvent::Started, this, &AAuroraGamepadController::HandleTogglePause);
    if (Actions.RecenterCameraAction)
        Enhanced->BindAction(Actions.RecenterCameraAction, ETriggerEvent::Started, this, &AAuroraGamepadController::HandleRecenterCamera);
    if (Actions.DpadCameraAction)
        Enhanced->BindAction(Actions.DpadCameraAction, ETriggerEvent::Started, this, &AAuroraGamepadController::HandleDpadCameraPreset);
    if (Actions.DpadEmoteAction)
        Enhanced->BindAction(Actions.DpadEmoteAction, ETriggerEvent::Started, this, &AAuroraGamepadController::HandleDpadEmote);
    if (Actions.DpadElementPrevAction)
        Enhanced->BindAction(Actions.DpadElementPrevAction, ETriggerEvent::Started, this, &AAuroraGamepadController::HandleDpadElementPrev);
    if (Actions.DpadElementNextAction)
        Enhanced->BindAction(Actions.DpadElementNextAction, ETriggerEvent::Started, this, &AAuroraGamepadController::HandleDpadElementNext);
}

void AAuroraGamepadController::OnMove(const FInputActionValue& Value)
{
    MoveInput = ShapeStick(Value.Get<FVector2D>(), Profile.DeadZone, Profile.MoveResponseExponent, Profile.OuterDeadZone);
}

void AAuroraGamepadController::OnLook(const FInputActionValue& Value)
{
    LookInput = ShapeStick(Value.Get<FVector2D>(), Profile.DeadZone, Profile.ResponseExponent, Profile.OuterDeadZone);
}

void AAuroraGamepadController::ClearMove(const FInputActionValue&) { MoveInput = FVector2D::ZeroVector; }
void AAuroraGamepadController::ClearLook(const FInputActionValue&) { LookInput = FVector2D::ZeroVector; }

void AAuroraGamepadController::HandleJumpStart()
{
    if (ACharacter* ControlledChar = GetCharacter())
    {
        ControlledChar->Jump();
        PlayDynamicGamepadRumble(EAuroraRumblePreset::LightTap);
    }
}

void AAuroraGamepadController::HandleJumpStop()
{
    if (ACharacter* ControlledChar = GetCharacter())
    {
        ControlledChar->StopJumping();
    }
}

void AAuroraGamepadController::HandleDash()
{
    PlayDynamicGamepadRumble(EAuroraRumblePreset::DashBurst);
    OnDashPressed.Broadcast();
}

void AAuroraGamepadController::HandleMelee()
{
    PlayDynamicGamepadRumble(EAuroraRumblePreset::DashBurst);
    OnMeleePressed.Broadcast();
}

void AAuroraGamepadController::HandleScanPulse()
{
    PlayDynamicGamepadRumble(EAuroraRumblePreset::ScanPulse);
    OnScanPulsePressed.Broadcast();
}

void AAuroraGamepadController::HandleShieldStart()
{
    PlayDynamicGamepadRumble(EAuroraRumblePreset::LightTap);
    OnShieldChanged.Broadcast(true);
}

void AAuroraGamepadController::HandleShieldStop() { OnShieldChanged.Broadcast(false); }

void AAuroraGamepadController::HandleFire()
{
    PlayDynamicGamepadRumble(EAuroraRumblePreset::LightTap);
    OnFirePressed.Broadcast();
}

void AAuroraGamepadController::HandleAimStart() { OnAimChanged.Broadcast(true); }
void AAuroraGamepadController::HandleAimStop() { OnAimChanged.Broadcast(false); }
void AAuroraGamepadController::HandleSprintStart() { OnSprintChanged.Broadcast(true); }
void AAuroraGamepadController::HandleSprintStop() { OnSprintChanged.Broadcast(false); }

void AAuroraGamepadController::HandleToggleMap()
{
    bMapOpen = !bMapOpen;
    PlayDynamicGamepadRumble(EAuroraRumblePreset::LightTap);
    OnMapToggled.Broadcast(bMapOpen);
}

void AAuroraGamepadController::HandleTogglePause()
{
    bPausedState = !bPausedState;
    PlayDynamicGamepadRumble(EAuroraRumblePreset::LightTap);
    OnPauseToggled.Broadcast(bPausedState);
}

void AAuroraGamepadController::HandleRecenterCamera()
{
    if (const APawn* ControlledPawn = GetPawn())
    {
        const FRotator ActorRot = ControlledPawn->GetActorRotation();
        SetControlRotation(FRotator(-15.0f, ActorRot.Yaw, 0.0f));
        PlayDynamicGamepadRumble(EAuroraRumblePreset::LightTap);
    }
}

void AAuroraGamepadController::HandleDpadCameraPreset()
{
    ActiveCameraPreset = static_cast<EAuroraCameraPreset>((static_cast<uint8>(ActiveCameraPreset) + 1) % 3);
    PlayDynamicGamepadRumble(EAuroraRumblePreset::LightTap);
    OnCameraPresetChanged.Broadcast(ActiveCameraPreset);
}

void AAuroraGamepadController::HandleDpadEmote()
{
    PlayDynamicGamepadRumble(EAuroraRumblePreset::LightTap);
    OnEmotePressed.Broadcast();
}

void AAuroraGamepadController::HandleDpadElementPrev()
{
    ActiveElement = static_cast<EAuroraElementMode>((static_cast<uint8>(ActiveElement) + 3) % 4);
    PlayDynamicGamepadRumble(EAuroraRumblePreset::LightTap);
    OnElementChanged.Broadcast(ActiveElement);
}

void AAuroraGamepadController::HandleDpadElementNext()
{
    ActiveElement = static_cast<EAuroraElementMode>((static_cast<uint8>(ActiveElement) + 1) % 4);
    PlayDynamicGamepadRumble(EAuroraRumblePreset::LightTap);
    OnElementChanged.Broadcast(ActiveElement);
}
