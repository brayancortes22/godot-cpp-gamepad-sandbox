# AAA C++20 Gamepad 3D Sandbox (Xbox XInput + Blender 3D + Godot / Unreal Bridges)

Sandbox modular en **C++20** diseñado por **Brayan Cortés (`bscl`)** para compartir con **Diego Arias** y **Claude**, permitiendo probar controles Xbox físicos y virtuales (app móvil con emulación XInput/ViGEm) en tiempo real sobre un humanoide 3D y mapa de pruebas hechos en **Blender 5.2**, junto con adaptadores listos para **Godot 4 / Aurora Engine C++** y **Unreal Engine 5 C++**.

## Qué incluye el repositorio

- **`assets/blender/` & `assets/models/`**: Script headless de Blender 5.2 (`generate_assets.py`, `mesh_builders.py`), fuente editable `humanoid_and_arena.blend` y exportaciones glTF 2.0:
  - `humanoid.glb`: Humanoide táctico de 1.80m, 13 huesos y 4 animaciones (`Idle`, `Walk`, `Run`, `Jump`).
  - `test_arena.glb`: Mapa de pruebas 40×40m con rampa inclinada, plataforma elevada, 3 bloques de salto, 4 coberturas y pad luminoso de vibración háptica.
- **`core/`**: Lógica C++20 pura sin dependencias de motor ni SO (deadzone radial escalada, curvas de cámara AAA, cambio automático Teclado ↔ Mando, locomoción 3ª persona con salto + *coyote time* + *jump buffer* + *dash* + colisiones de arena).
- **`sandbox_win32/`**: Ejecutable nativo de Windows (**C++20 + `xinput1_4` + OpenGL 3D**) que carga los `.glb` de Blender y lee tu mando Xbox físico o virtual en los 4 slots con hot-plug y vibración dual.
- **`integrations/godot_cpp/`**: Puente C++ (`godot-cpp`) conectado a `godot::Input` (SDL3) + `CharacterBody3D`.
- **`integrations/unreal_cpp/`**: Puente C++ para **Unreal Engine 5** usando **Enhanced Input** (`UEnhancedInputComponent`, `UInputMappingContext`, `PlayDynamicForceFeedback`).
- **`CLAUDE.md`**: Guía técnica directa para que **Claude** entienda el hardware local, el mapeo de ejes/botones/vibración y cómo integrar el código en Godot o Unreal sin anti-patrones.

## Controles en el Sandbox 3D

| Control Xbox | Teclado (Fallback) | Acción |
|---|---|---|
| Stick Izquierdo | `W A S D` | Mover humanoide (relativo a cámara) |
| Stick Derecho | Flechas `↑ ↓ ← →` | Orbitar cámara 3ª persona |
| Botón `A` | `Espacio` | Saltar (con *coyote time* y *jump buffer*) |
| Botón `B` | `Ctrl` | *Dash* con vibración háptica |
| `LB` / `L3` / Gatillo `RT` | `Shift` | Correr (*Sprint*) |
| Botón `Y` | — | Probar motores de vibración |
| `Start` | — | Reiniciar al punto inicial |
| — | `Esc` | Cerrar sandbox |

## Compilar y ejecutar rápido (Windows)

```powershell
.\run_sandbox.cmd          # Compila si hace falta y abre el sandbox 3D
.\run_sandbox.cmd -Diag    # Diagnóstico JSON de mandos XInput + verificación .glb
.\run_sandbox.cmd -Rumble  # Diagnóstico + pulso corto de vibración (180 ms)
```

Consulta [CLAUDE.md](CLAUDE.md) para el detalle completo de arquitectura, compatibilidad con controles virtuales desde celular y guía de integración para Godot 4 y Unreal Engine 5.
