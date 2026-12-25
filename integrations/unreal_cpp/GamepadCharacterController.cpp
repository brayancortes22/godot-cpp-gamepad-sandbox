#include "GamepadCharacterController.h"

#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"

AGamepadCharacterController::AGamepadCharacterController() {
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeedCmPerSec;
    GetCharacterMovement()->JumpZVelocity = 840.0f;  // 8.4 m/s in UE centimeters

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 540.0f;  // 5.4 m
    CameraBoom->bUsePawnControlRotation = true;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;
}

void AGamepadCharacterController::BeginPlay() {
    Super::BeginPlay();
    if (const auto* PC = Cast<APlayerController>(Controller)) {
        if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer())) {
            if (DefaultMappingContext) {
                Subsystem->AddMappingContext(DefaultMappingContext, 0);
            }
        }
    }
}

void AGamepadCharacterController::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) {
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    auto* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
    if (!EnhancedInput) return;

    if (MoveAction) EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ThisClass::HandleMove);
    if (LookAction) EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &ThisClass::HandleLook);
    if (JumpAction) {
        EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
        EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
    }
    if (SprintAction) {
        EnhancedInput->BindAction(SprintAction, ETriggerEvent::Started, this, &ThisClass::HandleSprintStart);
        EnhancedInput->BindAction(SprintAction, ETriggerEvent::Completed, this, &ThisClass::HandleSprintStop);
    }
    if (DashAction) EnhancedInput->BindAction(DashAction, ETriggerEvent::Started, this, &ThisClass::HandleDash);
}

void AGamepadCharacterController::HandleMove(const FInputActionValue& Value) {
    const FVector2D Raw = Value.Get<FVector2D>();
    const aaa_input::Vec2 Curved = aaa_input::GamepadNormalizer::apply_scaled_radial_deadzone(
        {Raw.X, Raw.Y},
        TuningConfig.left_inner_deadzone,
        TuningConfig.left_outer_deadzone,
        TuningConfig.move_response_curve);
    if (!Controller || (Curved.x == 0.0f && Curved.y == 0.0f)) return;

    const FRotator YawRot(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
    const FVector Forward = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
    const FVector Right = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
    AddMovementInput(Forward, Curved.y);
    AddMovementInput(Right, Curved.x);
}

void AGamepadCharacterController::HandleLook(const FInputActionValue& Value) {
    const FVector2D Raw = Value.Get<FVector2D>();
    const aaa_input::Vec2 Curved = aaa_input::GamepadNormalizer::apply_scaled_radial_deadzone(
        {Raw.X, Raw.Y},
        TuningConfig.right_inner_deadzone,
        TuningConfig.right_outer_deadzone,
        TuningConfig.look_response_curve);
    const float Dt = GetWorld() ? GetWorld()->GetDeltaSeconds() : (1.0f / 60.0f);
    AddControllerYawInput(Curved.x * FMath::RadiansToDegrees(TuningConfig.camera_yaw_speed_rad) * Dt);
    AddControllerPitchInput(-Curved.y * FMath::RadiansToDegrees(TuningConfig.camera_pitch_speed_rad) * Dt);
}

void AGamepadCharacterController::HandleSprintStart() {
    GetCharacterMovement()->MaxWalkSpeed = SprintSpeedCmPerSec;
}

void AGamepadCharacterController::HandleSprintStop() {
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeedCmPerSec;
}

void AGamepadCharacterController::HandleDash() {
    const FVector Dir = GetLastMovementInputVector().IsNearlyZero()
                            ? GetActorForwardVector()
                            : GetLastMovementInputVector().GetSafeNormal();
    LaunchCharacter(Dir * 1500.0f, true, false);  // 15 m/s in UE centimeters
    TriggerRumble(aaa_input::RumblePreset::DashBurst);
}

void AGamepadCharacterController::Landed(const FHitResult& Hit) {
    Super::Landed(Hit);
    TriggerRumble(aaa_input::RumblePreset::HeavyLanding);
}

void AGamepadCharacterController::TriggerRumble(aaa_input::RumblePreset Preset) const {
    auto* PC = Cast<APlayerController>(Controller);
    if (!PC) return;
    const auto Cmd = aaa_input::GamepadNormalizer::preset_to_rumble(Preset);
    if (Cmd.duration_sec <= 0.0f) return;

    // Low-frequency -> Left Large motor; High-frequency -> Right Small motor.
    PC->PlayDynamicForceFeedback(Cmd.low_freq_motor, Cmd.duration_sec, true, false, false, false);
    PC->PlayDynamicForceFeedback(Cmd.high_freq_motor, Cmd.duration_sec, false, false, false, true);
}
