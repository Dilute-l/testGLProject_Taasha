cmake_minimum_required(VERSION 3.20)
project(HalfScreenDemo VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(battle_core
    src/game/Geometry.cpp
    src/game/Attack.cpp
    src/game/HalfPlaneAttack.cpp
    src/game/OutsideCircleAttack.cpp
    src/game/LineAttack.cpp
    src/game/RotatingLineAttack.cpp
    src/game/AttackFactory.cpp
    src/game/bosses/cross_spin/Boss.cpp
    src/game/BattleWorld.cpp)
target_include_directories(battle_core PUBLIC src)

if(WIN32)
    add_executable(half_screen_demo
        src/main.cpp
        src/SmokeTest.cpp
        src/platform/Window.cpp
        src/render/GlApi.cpp
        src/render/Renderer2D.cpp)
    target_include_directories(half_screen_demo PRIVATE src)
    target_compile_definitions(half_screen_demo PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
    target_link_libraries(half_screen_demo PRIVATE battle_core opengl32 gdi32 user32)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(battle_tests tests/BattleTests.cpp)
    target_link_libraries(battle_tests PRIVATE battle_core)
    add_test(NAME battle_rules COMMAND battle_tests)
    add_executable(half_plane_attack_tests tests/HalfPlaneAttackTests.cpp)
    target_link_libraries(half_plane_attack_tests PRIVATE battle_core)
    add_test(NAME half_plane_attack_rules COMMAND half_plane_attack_tests)
    add_executable(attack_tests tests/AttackTests.cpp)
    target_link_libraries(attack_tests PRIVATE battle_core)
    add_test(NAME moving_attack_rules COMMAND attack_tests)
    add_executable(warning_motion_tests tests/WarningMotionTests.cpp)
    target_link_libraries(warning_motion_tests PRIVATE battle_core)
    add_test(NAME warning_motion_sequence COMMAND warning_motion_tests)
    add_executable(rotating_line_tests tests/RotatingLineAttackTests.cpp)
    target_link_libraries(rotating_line_tests PRIVATE battle_core)
    add_test(NAME rotating_line_rules COMMAND rotating_line_tests)
    add_executable(cross_spin_boss_tests tests/CrossSpinBossTests.cpp)
    target_link_libraries(cross_spin_boss_tests PRIVATE battle_core)
    add_test(NAME cross_spin_boss_rules COMMAND cross_spin_boss_tests)
endif()

if(MSVC)
    foreach(target battle_core half_screen_demo battle_tests half_plane_attack_tests attack_tests warning_motion_tests rotating_line_tests cross_spin_boss_tests)
        if(TARGET ${target})
            target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
        endif()
    endforeach()
else()
    target_compile_options(battle_core PRIVATE -Wall -Wextra -Wpedantic)
endif()
