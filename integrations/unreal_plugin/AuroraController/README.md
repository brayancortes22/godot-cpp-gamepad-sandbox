# Aurora Controller v1.1 — Plugin C++ para Unreal Engine 5 (AURORA CERO)

Plugin C++ modular basado en **Enhanced Input** listo para copiar en `TuProyecto/Plugins/AuroraController/`.
Compatible con **mandos físicos (Xbox / DualSense)**, **mandos virtuales desde celular (XInput / ViGEmBus)** y **Teclado/Ratón** con cambio automático de dispositivo para HUD.

## Correcciones críticas frente a v1.0
1. **Error de compilación corregido:** se eliminó `Params.IntensityMultiplier` (inexistente en `FForceFeedbackParameters` en UE5) y se usa `ForceFeedbackScale` + `PlayDynamicForceFeedback` sin exigir assets previos.
2. **Slider de cámara corregido:** `LookDegreesPerSecond` pasó de `ClampMax="50.0"` a `ClampMax="540.0"` (default `180°/s`).
3. **Zona muerta externa (`OuterDeadZone = 0.95`)** y curva dedicada para movimiento (`MoveResponseExponent = 1.35`) + cámara (`ResponseExponent = 2.2`).
4. **Cero *sticky input*:** limpia `MoveInput`/`LookInput` en `OnUnPossess()`, `EndPlay()` y al pausar, y resetea `bContextAdded`.
5. **Compatibilidad UE 5.0 → 5.5:** `#if ENGINE_MINOR_VERSION >= 1` en `InputKey()` para detección automática **Teclado/Ratón ↔ Mando**.
6. **Arquitectura modular (<180 líneas por archivo):** `AuroraStickMath.h` (testeado con pruebas unitarias C++20), `AuroraGamepadTypes.h`, `AuroraGamepadController.h/.cpp` y `AuroraGamepadBindings.cpp`.

## Instalación rápida en Unreal Engine 5
1. Cierra Unreal Editor y copia `AuroraController` a `TuProyecto/Plugins/AuroraController`.
2. Regenera archivos de proyecto y compila el target **Development Editor** (UE 5.0–5.5).
3. Activa los plugins **Aurora Controller** y **Enhanced Input** y reinicia el editor.
4. Crea tus `Input Actions` (`IA_AuroraMove` y `IA_AuroraLook` como `Axis2D`; y las acciones de botones opcionales como `Digital (bool)`):
   - `A`: `IA_Jump` · `B`: `IA_Dash` · `X`: `IA_Melee` · `Y`: `IA_ScanPulse`
   - `LB`: `IA_Shield` · `RB`: `IA_Fire` · `LT`: `IA_Aim` · `RT`/`L3`: `IA_Sprint`
   - `Back/View`: `IA_ToggleMap` · `Start/Menu`: `IA_TogglePause` · `R3`: `IA_RecenterCamera`
   - `D-Pad`: `IA_DpadCamera` (`▲`), `IA_DpadEmote` (`▼`), `IA_DpadElementPrev` (`◄`), `IA_DpadElementNext` (`►`)
5. Crea `IMC_AuroraGamepad` (mando) y opcionalmente `IMC_AuroraKeyboard` (teclado/ratón fallback).
6. Crea un Blueprint hijo de `AAuroraGamepadController`, asigna los contextos y las acciones en `Class Defaults`, y suscríbete en Blueprint o C++ a los eventos (`OnDashPressed`, `OnMeleePressed`, `OnScanPulsePressed`, `OnShieldChanged`, `OnFirePressed`, `OnMapToggled`, `OnPauseToggled`, `OnInputDeviceChanged`, etc.).

## Cómo probarlo sin control físico usando tu celular (para Diego)
1. Instala **ViGEmBus** en Windows + **Monect PC Remote** o **DroidJoy** (en PC y celular).
2. Selecciona modo **XInput / Xbox 360 Controller** dentro de la app del celular.
3. Valida primero en segundos con el sandbox local:
   ```powershell
   .\run_sandbox.cmd -Diag
   ```
   Si aparece `"connected": true` en alguno de los slots `0..3`, **Unreal Engine 5 lo reconocerá automáticamente** al presionar Play.
4. Si no usas celular ni mando, asigna `KeyboardMappingContext` y el plugin alternará automáticamente a modo `KeyboardMouse`.
