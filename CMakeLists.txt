cmake_minimum_required(VERSION 3.20)
project(godot_cpp_gamepad_sandbox VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(aaa_gamepad_core STATIC
    core/gamepad_normalizer.cpp
    core/character_locomotion.cpp
    core/gameplay_actions.cpp
)
target_include_directories(aaa_gamepad_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(MSVC)
    target_compile_options(aaa_gamepad_core PRIVATE /W4)
else()
    target_compile_options(aaa_gamepad_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_executable(test_gamepad_core tests/test_gamepad_core.cpp)
target_link_libraries(test_gamepad_core PRIVATE aaa_gamepad_core)
if(NOT MSVC)
    target_compile_options(test_gamepad_core PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME GamepadCoreUnitTests COMMAND test_gamepad_core)

add_executable(test_aurora_plugin_math tests/test_aurora_plugin_math.cpp)
target_include_directories(test_aurora_plugin_math PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
if(NOT MSVC)
    target_compile_options(test_aurora_plugin_math PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME AuroraPluginMathTests COMMAND test_aurora_plugin_math)

if(WIN32)
    add_executable(gamepad_3d_sandbox
        sandbox_win32/xinput_backend.cpp
        sandbox_win32/glb_mesh_loader.cpp
        sandbox_win32/sandbox_renderer.cpp
        sandbox_win32/hud_overlay.cpp
        sandbox_win32/main.cpp
    )
    target_link_libraries(gamepad_3d_sandbox PRIVATE
        aaa_gamepad_core
        xinput1_4
        opengl32
        gdi32
        user32
    )
    if(MSVC)
        target_compile_options(gamepad_3d_sandbox PRIVATE /W4)
    else()
        target_compile_options(gamepad_3d_sandbox PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()
