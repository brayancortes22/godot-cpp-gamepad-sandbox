#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <string>

#include "core/character_locomotion.hpp"
#include "core/gamepad_normalizer.hpp"
#include "core/gameplay_actions.hpp"
#include "glb_mesh_loader.hpp"
#include "hud_overlay.hpp"
#include "sandbox_renderer.hpp"
#include "xinput_backend.hpp"

namespace {

bool g_running = true;

LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_CLOSE || msg == WM_DESTROY || (msg == WM_KEYDOWN && wp == VK_ESCAPE)) {
        g_running = false;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

std::string resolve_asset(const std::string& rel_path) {
    namespace fs = std::filesystem;
    if (fs::exists(rel_path)) return rel_path;
    const fs::path p1 = fs::path("..") / rel_path;
    if (fs::exists(p1)) return p1.string();
    const fs::path p2 = fs::path("..") / ".." / rel_path;
    if (fs::exists(p2)) return p2.string();
    return rel_path;
}

void merge_keyboard_fallback(aaa_input::GamepadProcessedState& in, uint16_t& prev_kb_mask, bool& kb_used) {
    using aaa_input::GamepadButton;
    const auto down = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };
    float mx = 0.0f, my = 0.0f, lx = 0.0f, ly = 0.0f;
    if (down('A')) mx -= 1.0f;
    if (down('D')) mx += 1.0f;
    if (down('W')) my += 1.0f;
    if (down('S')) my -= 1.0f;
    if (down(VK_LEFT)) lx -= 0.7f;
    if (down(VK_RIGHT)) lx += 0.7f;
    if (down(VK_UP)) ly += 0.6f;
    if (down(VK_DOWN)) ly -= 0.6f;

    uint16_t kb_mask = 0;
    if (down(VK_SPACE)) kb_mask |= static_cast<uint16_t>(GamepadButton::SouthA);
    if (down(VK_CONTROL)) kb_mask |= static_cast<uint16_t>(GamepadButton::EastB);
    if (down('E')) kb_mask |= static_cast<uint16_t>(GamepadButton::WestX);
    if (down('Q')) kb_mask |= static_cast<uint16_t>(GamepadButton::NorthY);
    if (down('F')) kb_mask |= static_cast<uint16_t>(GamepadButton::RightShoulder);
    if (down('G')) kb_mask |= static_cast<uint16_t>(GamepadButton::LeftShoulder);
    if (down('M')) kb_mask |= static_cast<uint16_t>(GamepadButton::Back);
    if (down('P')) kb_mask |= static_cast<uint16_t>(GamepadButton::Start);
    if (down(VK_SHIFT)) kb_mask |= static_cast<uint16_t>(GamepadButton::LeftThumb);
    if (down('1')) kb_mask |= static_cast<uint16_t>(GamepadButton::DpadLeft);
    if (down('2')) kb_mask |= static_cast<uint16_t>(GamepadButton::DpadRight);
    if (down('C')) kb_mask |= static_cast<uint16_t>(GamepadButton::DpadUp);
    if (down('R')) kb_mask |= static_cast<uint16_t>(GamepadButton::DpadDown);

    const uint16_t kb_just_pressed = static_cast<uint16_t>(kb_mask & ~prev_kb_mask);
    prev_kb_mask = kb_mask;

    kb_used = (mx != 0.0f || my != 0.0f || lx != 0.0f || ly != 0.0f || kb_mask != 0);
    if (!kb_used) return;
    if (in.move_axis.x == 0.0f && in.move_axis.y == 0.0f) in.move_axis = {mx, my};
    if (in.look_axis.x == 0.0f && in.look_axis.y == 0.0f) in.look_axis = {lx, ly};
    in.buttons_held |= kb_mask;
    in.buttons_just_pressed |= kb_just_pressed;
}

}  // namespace

int main(int argc, char** argv) {
    bool diag_mode = false;
    bool rumble_test = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg(argv[i]);
        if (arg == "--diag") diag_mode = true;
        if (arg == "--rumble-test") rumble_test = true;
    }

    const auto humanoid_model = aaa_sandbox::load_glb_model(resolve_asset("assets/models/humanoid.glb"));
    const auto arena_model = aaa_sandbox::load_glb_model(resolve_asset("assets/models/test_arena.glb"));

    aaa_sandbox::XInputBackend xinput;
    (void)xinput.poll_active();

    if (diag_mode || rumble_test) {
        std::cout << "XINPUT_DIAG=" << xinput.dump_diagnostics_json() << "\n";
        std::cout << "GLB_HUMANOID loaded=" << (humanoid_model.loaded ? "true" : "false")
                  << " prims=" << humanoid_model.primitives.size()
                  << " verts=" << humanoid_model.total_vertices
                  << " tris=" << humanoid_model.total_triangles << "\n";
        std::cout << "GLB_ARENA loaded=" << (arena_model.loaded ? "true" : "false")
                  << " prims=" << arena_model.primitives.size()
                  << " verts=" << arena_model.total_vertices
                  << " tris=" << arena_model.total_triangles << "\n";
        if (rumble_test) {
            xinput.trigger_rumble(aaa_input::GamepadNormalizer::preset_to_rumble(aaa_input::RumblePreset::DashBurst));
            Sleep(180);
            xinput.stop_all_rumble();
            std::cout << "RUMBLE_TEST=OK\n";
        }
        return (humanoid_model.loaded && arena_model.loaded) ? 0 : 1;
    }

    const HINSTANCE hinst = GetModuleHandleA(nullptr);
    WNDCLASSA wc{};
    wc.style = CS_OWNDC;
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = hinst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = "AAAGamepadSandboxWnd";
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowExA(
        0, wc.lpszClassName, "AAA C++20 Gamepad 3D Sandbox",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, 1280, 720,
        nullptr, nullptr, hinst, nullptr);
    HDC hdc = GetDC(hwnd);

    PIXELFORMATDESCRIPTOR pfd{};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    SetPixelFormat(hdc, ChoosePixelFormat(hdc, &pfd), &pfd);
    HGLRC hglrc = wglCreateContext(hdc);
    wglMakeCurrent(hdc, hglrc);

    aaa_sandbox::SandboxRenderer renderer;
    aaa_sandbox::HudOverlay hud;
    renderer.init_gl();

    aaa_input::GamepadTuningConfig tuning{};
    aaa_input::GamepadNormalizer normalizer(tuning);
    aaa_input::CharacterLocomotion locomotion{};
    aaa_input::GameplayActions actions{};

    auto prev_time = std::chrono::steady_clock::now();
    float hud_accum = 0.0f;
    uint16_t prev_kb_mask = 0;

    while (g_running) {
        MSG msg{};
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }

        const auto now = std::chrono::steady_clock::now();
        const float dt = std::chrono::duration<float>(now - prev_time).count();
        prev_time = now;

        const auto raw = xinput.poll_active();
        bool kb_used = false;
        auto processed = normalizer.process(raw, false);
        merge_keyboard_fallback(processed, prev_kb_mask, kb_used);

        aaa_input::StepOutput loco_out{};
        if (!actions.state().paused) {
            loco_out = locomotion.step(processed, tuning, dt);
        }
        const auto act_out = actions.step(processed, locomotion.state(), loco_out.jumped_this_frame, dt);
        if (act_out.request_reset_spawn) locomotion.reset_to_spawn();
        if (act_out.request_recenter_camera) locomotion.recenter_camera();

        const auto rumble = (act_out.requested_rumble != aaa_input::RumblePreset::None)
                                ? act_out.requested_rumble
                                : loco_out.requested_rumble;
        if (rumble != aaa_input::RumblePreset::None && raw.connected) {
            xinput.trigger_rumble(aaa_input::GamepadNormalizer::preset_to_rumble(rumble));
        }
        xinput.update_rumble(dt);

        RECT rc{};
        GetClientRect(hwnd, &rc);
        const int w = rc.right - rc.left;
        const int h = rc.bottom - rc.top;
        renderer.render_frame(w, h, arena_model, humanoid_model, locomotion.state(), locomotion.config(), actions.state());
        hud.render(w, h, processed, locomotion.state(), actions.state());
        SwapBuffers(hdc);

        hud_accum += dt;
        if (hud_accum >= 0.10f) {
            hud_accum = 0.0f;
            const auto& ast = actions.state();
            char title[256];
            std::snprintf(
                title, sizeof(title),
                "AAA Gamepad 3D | Slot %u [%s] | %s | Elem:%s | %s | Score:%u | A:2xJump B:Dash X:Melee Y:Scan LB:Shield RB:Fire Back:Map Start:Pause",
                raw.slot_index, raw.connected ? "XBOX OK" : "WASD",
                ast.last_action, aaa_input::GameplayActions::element_name(ast.element),
                aaa_input::GameplayActions::camera_preset_name(ast.camera_preset), ast.score);
            SetWindowTextA(hwnd, title);
        }
    }

    xinput.stop_all_rumble();
    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(hglrc);
    ReleaseDC(hwnd, hdc);
    DestroyWindow(hwnd);
    return 0;
}
