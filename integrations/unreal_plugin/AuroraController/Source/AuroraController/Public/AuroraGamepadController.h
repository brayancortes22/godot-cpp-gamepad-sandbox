#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "Runtime/Launch/Resources/Version.h"
#include "AuroraGamepadTypes.h"
#include "AuroraGamepadController.generated.h"

class UInputAction;
class UInputMappingContext;
class UForceFeedbackEffect;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAuroraDeviceModeChangedSignature, EAuroraInputDeviceMode, NewMode);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAuroraBoolStateSignature, bool, bActive);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAuroraElementChangedSignature, EAuroraElementMode, NewElement);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAuroraCameraPresetSignature, EAuroraCameraPreset, NewPreset);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FAuroraSimpleActionSignature);

UCLASS(Blueprintable)
class AURORACONTROLLER_API AAuroraGamepadController : public APlayerController
{
    GENERATED_BODY()

public:
    AAuroraGamepadController();

    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void OnUnPossess() override;
    virtual void SetupInputComponent() override;
    virtual void Tick(float DeltaSeconds) override;

#if ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 1)
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
#else
    virtual bool InputKey(FKey Key, EInputEvent EventType, float AmountDepressed, bool bGamepad) override;
#endif

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aurora|Gamepad")
    FAuroraGamepadProfile Profile;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aurora|Input")
    TObjectPtr<UInputMappingContext> MappingContext;

    // Optional second context for Keyboard & Mouse fallback (works seamlessly alongside Gamepad/Phone).
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aurora|Input")
    TObjectPtr<UInputMappingContext> KeyboardMappingContext;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aurora|Input")
    TObjectPtr<UInputAction> MoveAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aurora|Input")
    TObjectPtr<UInputAction> LookAction;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aurora|Input")
    FAuroraInputActionSet Actions;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aurora|Input")
    int32 MappingPriority = 0;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aurora|Input")
    int32 KeyboardMappingPriority = 0;

    // Blueprint & C++ Delegates for UI prompts, animations, combat, map, and pause menus.
    UPROPERTY(BlueprintAssignable, Category = "Aurora|Events")
    FAuroraDeviceModeChangedSignature OnInputDeviceChanged;
    UPROPERTY(BlueprintAssignable, Category = "Aurora|Events")
    FAuroraSimpleActionSignature OnDashPressed;
    UPROPERTY(BlueprintAssignable, Category = "Aurora|Events")
    FAuroraSimpleActionSignature OnMeleePressed;
    UPROPERTY(BlueprintAssignable, Category = "Aurora|Events")
    FAuroraSimpleActionSignature OnScanPulsePressed;
    UPROPERTY(BlueprintAssignable, Category = "Aurora|Events")
    FAuroraSimpleActionSignature OnFirePressed;
    UPROPERTY(BlueprintAssignable, Category = "Aurora|Events")
    FAuroraSimpleActionSignature OnEmotePressed;
    UPROPERTY(BlueprintAssignable, Category = "Aurora|Events")
    FAuroraBoolStateSignature OnShieldChanged;
    UPROPERTY(BlueprintAssignable, Category = "Aurora|Events")
    FAuroraBoolStateSignature OnAimChanged;
    UPROPERTY(BlueprintAssignable, Category = "Aurora|Events")
    FAuroraBoolStateSignature OnSprintChanged;
    UPROPERTY(BlueprintAssignable, Category = "Aurora|Events")
    FAuroraBoolStateSignature OnMapToggled;
    UPROPERTY(BlueprintAssignable, Category = "Aurora|Events")
    FAuroraBoolStateSignature OnPauseToggled;
    UPROPERTY(BlueprintAssignable, Category = "Aurora|Events")
    FAuroraElementChangedSignature OnElementChanged;
    UPROPERTY(BlueprintAssignable, Category = "Aurora|Events")
    FAuroraCameraPresetSignature OnCameraPresetChanged;

    UFUNCTION(BlueprintCallable, Category = "Aurora|Gamepad")
    void SetGamepadProfile(const FAuroraGamepadProfile& NewProfile);

    UFUNCTION(BlueprintCallable, Category = "Aurora|Gamepad")
    void PlayGamepadFeedback(UForceFeedbackEffect* Effect, float Intensity = 1.0f);

    UFUNCTION(BlueprintCallable, Category = "Aurora|Gamepad")
    void PlayDynamicGamepadRumble(EAuroraRumblePreset Preset);

    UFUNCTION(BlueprintCallable, Category = "Aurora|Gamepad")
    void PlayCustomGamepadRumble(float LowFreqMotor, float HighFreqMotor, float DurationSeconds);

    UFUNCTION(BlueprintCallable, Category = "Aurora|Gamepad")
    void ResetGamepadInput();

    UFUNCTION(BlueprintPure, Category = "Aurora|Gamepad")
    EAuroraInputDeviceMode GetActiveInputDeviceMode() const { return ActiveDeviceMode; }

    UFUNCTION(BlueprintPure, Category = "Aurora|Gamepad")
    static FVector2D ShapeStick(FVector2D Raw, float DeadZone, float Exponent, float OuterDeadZone = 0.95f);

private:
    void SetActiveDeviceMode(EAuroraInputDeviceMode NewMode);
    void AddMappingContexts();
    void RemoveMappingContexts();

    // Bound in AuroraGamepadBindings.cpp
    void OnMove(const FInputActionValue& Value);
    void OnLook(const FInputActionValue& Value);
    void ClearMove(const FInputActionValue& Value);
    void ClearLook(const FInputActionValue& Value);
    void HandleJumpStart();
    void HandleJumpStop();
    void HandleDash();
    void HandleMelee();
    void HandleScanPulse();
    void HandleShieldStart();
    void HandleShieldStop();
    void HandleFire();
    void HandleAimStart();
    void HandleAimStop();
    void HandleSprintStart();
    void HandleSprintStop();
    void HandleToggleMap();
    void HandleTogglePause();
    void HandleRecenterCamera();
    void HandleDpadCameraPreset();
    void HandleDpadEmote();
    void HandleDpadElementPrev();
    void HandleDpadElementNext();

    FVector2D MoveInput = FVector2D::ZeroVector;
    FVector2D LookInput = FVector2D::ZeroVector;
    FVector2D SmoothedLook = FVector2D::ZeroVector;
    EAuroraInputDeviceMode ActiveDeviceMode = EAuroraInputDeviceMode::KeyboardMouse;
    EAuroraElementMode ActiveElement = EAuroraElementMode::PlasmaCyan;
    EAuroraCameraPreset ActiveCameraPreset = EAuroraCameraPreset::Standard;
    bool bContextAdded = false;
    bool bKeyboardContextAdded = false;
    bool bMapOpen = false;
    bool bPausedState = false;
};
