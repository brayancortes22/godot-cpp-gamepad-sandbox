#pragma once

#include "CoreMinimal.h"
#include "AuroraGamepadTypes.generated.h"

class UInputAction;

UENUM(BlueprintType)
enum class EAuroraInputDeviceMode : uint8
{
    KeyboardMouse UMETA(DisplayName = "Keyboard & Mouse"),
    Gamepad       UMETA(DisplayName = "Gamepad (Physical or Virtual XInput)")
};

UENUM(BlueprintType)
enum class EAuroraRumblePreset : uint8
{
    None         = 0 UMETA(DisplayName = "None"),
    LightTap     = 1 UMETA(DisplayName = "Light Tap"),
    DashBurst    = 2 UMETA(DisplayName = "Dash Burst"),
    HeavyLanding = 3 UMETA(DisplayName = "Heavy Landing"),
    ScanPulse    = 4 UMETA(DisplayName = "Scan Pulse")
};

UENUM(BlueprintType)
enum class EAuroraElementMode : uint8
{
    PlasmaCyan  = 0 UMETA(DisplayName = "Plasma Cyan"),
    SolarOrange = 1 UMETA(DisplayName = "Solar Orange"),
    BioGreen    = 2 UMETA(DisplayName = "Bio Green"),
    VoidViolet  = 3 UMETA(DisplayName = "Void Violet")
};

UENUM(BlueprintType)
enum class EAuroraCameraPreset : uint8
{
    Standard      = 0 UMETA(DisplayName = "Standard 3rd Person"),
    CloseShoulder = 1 UMETA(DisplayName = "Close Shoulder"),
    TacticalHigh  = 2 UMETA(DisplayName = "Tactical High")
};

USTRUCT(BlueprintType)
struct FAuroraGamepadProfile
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gamepad", meta = (ClampMin = "0.0", ClampMax = "0.90"))
    float DeadZone = 0.14f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gamepad", meta = (ClampMin = "0.50", ClampMax = "1.0"))
    float OuterDeadZone = 0.95f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gamepad", meta = (ClampMin = "0.1", ClampMax = "5.0"))
    float MoveResponseExponent = 1.35f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gamepad", meta = (ClampMin = "0.1", ClampMax = "5.0"))
    float ResponseExponent = 2.2f;

    // Fixed ClampMax (was 50.0 vs default 180.0 in v1.0).
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gamepad", meta = (ClampMin = "10.0", ClampMax = "540.0"))
    float LookDegreesPerSecond = 180.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gamepad", meta = (ClampMin = "0.0", ClampMax = "60.0"))
    float SmoothingSpeed = 12.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gamepad")
    bool bInvertPitch = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gamepad", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float FeedbackScale = 0.65f;
};

// Optional Enhanced Input actions for full Xbox/DualSense/Virtual-Phone + Keyboard parity.
USTRUCT(BlueprintType)
struct FAuroraInputActionSet
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Actions|Core")
    TObjectPtr<UInputAction> JumpAction;           // A / Space

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Actions|Core")
    TObjectPtr<UInputAction> DashAction;           // B / Ctrl

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Actions|Combat")
    TObjectPtr<UInputAction> MeleeAction;          // X / E

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Actions|Combat")
    TObjectPtr<UInputAction> ScanPulseAction;      // Y / Q

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Actions|Combat")
    TObjectPtr<UInputAction> ShieldAction;         // LB / G (Hold)

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Actions|Combat")
    TObjectPtr<UInputAction> FireAction;           // RB / F

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Actions|Combat")
    TObjectPtr<UInputAction> AimAction;            // LT / Right Mouse (Hold)

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Actions|Core")
    TObjectPtr<UInputAction> SprintAction;         // RT or L3 / Shift (Hold)

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Actions|System")
    TObjectPtr<UInputAction> ToggleMapAction;      // Back/View / M

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Actions|System")
    TObjectPtr<UInputAction> TogglePauseAction;    // Start/Menu / P

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Actions|Camera")
    TObjectPtr<UInputAction> RecenterCameraAction; // R3

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Actions|DPad")
    TObjectPtr<UInputAction> DpadCameraAction;     // D-Pad Up / C

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Actions|DPad")
    TObjectPtr<UInputAction> DpadEmoteAction;      // D-Pad Down / R

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Actions|DPad")
    TObjectPtr<UInputAction> DpadElementPrevAction; // D-Pad Left / 1

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Actions|DPad")
    TObjectPtr<UInputAction> DpadElementNextAction; // D-Pad Right / 2
};
