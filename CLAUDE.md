# CLAUDE.md — AAA C++20 Gamepad Reference & Engine Integration Guide

> **Audience:** Claude / Claude Code working with **Diego Arias** and **Brayan Cortés (`bscl`)**.
> Read this file first before modifying controller code or integrating it into **Godot 4 / Aurora Engine** or **Unreal Engine 5**.

---

## 1. Repository Architecture (Engine-Agnostic Core + Adapters)

```
core/                                   # Pure C++20 math, deadzones, curves, locomotion, rumble presets (ZERO OS/engine deps)
sandbox_win32/                          # Playable Windows C++20 + xinput1_4 + OpenGL 3D app loading Blender .glb models
assets/blender/                         # Blender 5.2 headless generator + editable humanoid_and_arena.blend
assets/models/                          # glTF 2.0 exports: humanoid.glb (13 bones, Idle/Walk/Run/Jump) & test_arena.glb
integrations/unreal_plugin/AuroraController/  # Drop-in UE5 .uplugin (v1.1.0, UE 5.0-5.5, Enhanced Input + KBM/Phone auto-switch)
integrations/unreal_cpp/                # Reference ACharacter Enhanced Input example
integrations/godot_cpp/                 # Godot 4 / Aurora Engine C++ GDExtension bridge (godot::Input / SDL3)
tests/                                  # Standalone C++20 unit tests (core + AuroraController UE5 stick math)
```

**Golden Rule for Claude:**
Never poll raw Win32 `XInputGetState` inside **Godot** or **Unreal** gameplay loops (`_physics_process` / `Tick`).
- Use `sandbox_win32/xinput_backend.cpp` ONLY for local Windows standalone testing and hardware diagnostics (`--diag`, `--rumble-test`).
- In **Godot 4 / Aurora Engine**, read via `godot::Input` (backed by SDL3 `drivers/sdl/joypad_sdl.cpp`) and `InputMap` (`integrations/godot_cpp/src/godot_gamepad_bridge.cpp`).
- In **Unreal Engine 5**, read via **Enhanced Input** (`UInputMappingContext`, `UInputAction`, `UEnhancedInputComponent`) and trigger haptics via `APlayerController::PlayDynamicForceFeedback` (`integrations/unreal_cpp/GamepadCharacterController.cpp`).
- In BOTH engines, reuse `core/gamepad_normalizer.hpp` for consistent scaled radial deadzones and AAA response curves.

---

## 2. Verified Reference Hardware Profile (Captured Live)

- **Physical Controller Tested:** `8BitDo Pro 2 Wired Controller for Xbox`
- **USB Hardware ID:** `USB\VID_2DC8&PID_201E&REV_0114`
- **Windows XInput Virtual HID:** `HID\VID_045E&PID_02FF&IG_00` (`XboxComposite` -> `xinput1_4.dll` Slot 0)
- **Capabilities:** `SubType=1` (Gamepad), `SupportedButtonsMask=0xF3FF` (14 buttons), `LT/RT` 8-bit (`0..255`), 16-bit sticks (step `64`, 10-bit resolution), dual rumble motors (`0..65535`), Wired (`BatteryType=1`).

---

## 3. Physical vs. Mobile Virtual Controllers (Phone Gamepad Apps)

- **Recognized automatically without code changes:** Any mobile controller app that creates a virtual **XInput** device on Windows via **ViGEmBus** (e.g., Monect PC Remote, DroidJoy XInput mode, Parsec, Steam Link, reWASD). `XInputBackend::poll_active()` scans all 4 slots (`0..3`) every frame and hot-swaps automatically if Slot 0 unplugs or another slot receives input.
- **NOT recognized by raw XInput (`xinput1_4.dll`):** Legacy mobile apps using **DirectInput / vJoy** only or keyboard macros. Those require enabling XInput/ViGEm mode in the phone app, OR using **Godot's SDL3 driver** / **Unreal RawInput plugin**.
- **Native mobile touch controls (on-device):** Map virtual joysticks/buttons to the same `InputMap` actions (Godot `TouchScreenButton` / `InputEventAction`) or Unreal Touch Interface (`UInputAction`), keeping `core/` unchanged.

---

## 4. Cross-API Mapping Reference (XInput ↔ Godot 4 ↔ Unreal 5)

| Logical Action | `core::GamepadButton` | Windows XInput (`xinput.h`) | Godot 4 C++ (`godot::Input`) | Unreal 5 Enhanced Input (`EKeys`) |
|---|---|---|---|---|
| Move (2D) | `move_axis` | `sThumbLX`, `sThumbLY` (`+Y` up) | `JOY_AXIS_LEFT_X`, **`-JOY_AXIS_LEFT_Y`** | `Gamepad_Left2D` (`+Y` up) |
| Camera Look / Recenter | `look_axis` / `RightThumb` | `sThumbRX/Y`, `RIGHT_THUMB` | `JOY_AXIS_RIGHT_X`, **`-JOY_AXIS_RIGHT_Y`**, `JOY_BUTTON_RIGHT_STICK` | `Gamepad_Right2D`, `Gamepad_RightThumbstick` |
| Jump / Double Jump | `SouthA` | `XINPUT_GAMEPAD_A` (`0x1000`) | `JOY_BUTTON_A` | `Gamepad_FaceButton_Bottom` |
| Dash / Dodge | `EastB` | `XINPUT_GAMEPAD_B` (`0x2000`) | `JOY_BUTTON_B` | `Gamepad_FaceButton_Right` |
| Melee Shockwave | `WestX` | `XINPUT_GAMEPAD_X` (`0x4000`) | `JOY_BUTTON_X` | `Gamepad_FaceButton_Left` |
| Tactical Scan Pulse | `NorthY` | `XINPUT_GAMEPAD_Y` (`0x8000`) | `JOY_BUTTON_Y` | `Gamepad_FaceButton_Top` |
| Energy Shield (Hold) | `LeftShoulder` | `XINPUT_GAMEPAD_LEFT_SHOULDER` | `JOY_BUTTON_LEFT_SHOULDER` | `Gamepad_LeftShoulder` |
| Fire Projectile | `RightShoulder` | `XINPUT_GAMEPAD_RIGHT_SHOULDER` | `JOY_BUTTON_RIGHT_SHOULDER` | `Gamepad_RightShoulder` |
| ADS Aim / Sprint | `left_trigger` / `right_trigger` / `LeftThumb` | `bLeftTrigger`, `bRightTrigger`, `LEFT_THUMB` | `JOY_AXIS_TRIGGER_LEFT/RIGHT`, `JOY_BUTTON_LEFT_STICK` | `Gamepad_LeftTriggerAxis` / `RightTriggerAxis` |
| Tactical Map Toggle | `Back` | `XINPUT_GAMEPAD_BACK` (`0x0020`) | `JOY_BUTTON_BACK` | `Gamepad_Special_Left` |
| Pause (Hold: Reset) | `Start` | `XINPUT_GAMEPAD_START` (`0x0010`) | `JOY_BUTTON_START` | `Gamepad_Special_Right` |
| D-Pad (Cam/Elem/Emote) | `DpadUp/Down/Left/Right` | `XINPUT_GAMEPAD_DPAD_*` | `JOY_BUTTON_DPAD_*` | `Gamepad_DPad_*` |

### Critical Pitfalls to Avoid
1. **Godot Y-Axis Inversion:** Godot `JOY_AXIS_LEFT_Y` / `JOY_AXIS_RIGHT_Y` is **negative-up** (`-1.0` = stick pushed forward). Always negate when feeding `core::GamepadNormalizer`.
2. **Rumble Motor Channel Order:**
   - **XInput:** `wLeftMotorSpeed` = **low-frequency (strong)**, `wRightMotorSpeed` = **high-frequency (weak)**.
   - **Godot 4:** `start_joy_vibration(dev, weak_magnitude, strong_magnitude, duration)` — **weak goes FIRST, strong SECOND!**
   - **Unreal 5:** `PlayDynamicForceFeedback(intensity, duration, bLeftLarge, bLeftSmall, bRightLarge, bRightSmall)`.
3. **Scaled Radial Deadzone vs Axial Deadzone:** Always use `GamepadNormalizer::apply_scaled_radial_deadzone()` (`inner=0.16`, `outer=0.95`, `curve=1.35` move / `2.10` look). Axial deadzones cause snapping along cardinals; unscaled deadzones cause a velocity jump at the threshold.
4. **3D Asset Scale & Axes (Blender → Godot vs Unreal):**
   - `assets/models/humanoid.glb` (1.80m tall, 13 bones, clips `Idle`, `Walk`, `Run`, `Jump`) and `assets/models/test_arena.glb` are exported from **Blender 5.2** in glTF 2.0 (`+Y` up, 1 unit = 1 meter).
   - **Godot 4 / Aurora:** Import `.glb` directly (already meters, `+Y` up).
   - **Unreal Engine 5:** Import `.glb` via Unreal's built-in **Interchange / glTF importer** (auto-converts meters → centimeters and `+Y` up → `+Z` up). Notice Unreal C++ velocities in `GamepadCharacterController.cpp` are in **cm/s** (`450.0f` = `4.5 m/s`).

---

## 5. Build & Verification Commands (Windows)

```powershell
# 1. Regenerate 3D assets from Blender 5.2 (optional)
& "C:\Program Files\Blender Foundation\Blender 5.2\blender.exe" --background --python assets/blender/generate_assets.py

# 2. Configure & build C++20 core + unit tests + Win32 3D Sandbox
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build

# 3. Run unit tests
.\build\test_gamepad_core.exe

# 4. Probe connected Xbox / virtual XInput controllers + verify GLB loading
.\build\gamepad_3d_sandbox.exe --diag

# 5. Launch playable 3D OpenGL sandbox (Xbox controller + WASD fallback)
.\build\gamepad_3d_sandbox.exe
```
