cmake_minimum_required(VERSION 3.16)

project(typeAssist
    VERSION 0.1.0
    DESCRIPTION "System-wide typing assistant"
    LANGUAGES CXX
)

# ---- C++ settings -----------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---- Core engine library ----------------------------------------------------
# The engine knows nothing about Windows or AI. Later, the Windows hook and
# the AI layer will link against this library.
add_library(typeassist_core
    src/TextEngine.cpp
)

target_include_directories(typeassist_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Warnings
if(MSVC)
    target_compile_options(typeassist_core PRIVATE /W4)
else()
    target_compile_options(typeassist_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---- Platform-neutral integration layer -------------------------------------
# Shared types, interfaces, and action planning between the core engine and
# platform adapters. This layer stays independent of any operating system.
add_library(typeassist_platform
    src/platform/InputPlanner.cpp
    src/platform/InputSession.cpp
    src/platform/KeyTranslator.cpp
)

target_include_directories(typeassist_platform
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(typeassist_platform PUBLIC typeassist_core)

if(MSVC)
    target_compile_options(typeassist_platform PRIVATE /W4)
else()
    target_compile_options(typeassist_platform PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Compile-only check that the platform headers build on their own.
add_executable(typeassist_platform_headers
    tests/PlatformHeadersTest.cpp
)

target_link_libraries(typeassist_platform_headers PRIVATE typeassist_platform)

if(MSVC)
    target_compile_options(typeassist_platform_headers PRIVATE /W4)
else()
    target_compile_options(typeassist_platform_headers PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---- Windows integration layer ----------------------------------------------
if(WIN32)
    add_library(typeassist_windows
        src/windows/WindowsCharacterResolver.cpp
        src/windows/WindowsInputSink.cpp
        src/windows/WindowsKeyboardHook.cpp
        src/windows/WindowsMessageLoop.cpp
    )

    target_include_directories(typeassist_windows
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    target_link_libraries(typeassist_windows PUBLIC typeassist_platform user32)
    target_compile_definitions(typeassist_windows PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

    if(MSVC)
        target_compile_options(typeassist_windows PRIVATE /W4)
    else()
        target_compile_options(typeassist_windows PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()

# ---- Demo executable --------------------------------------------------------
add_executable(typeassist_demo
    src/main.cpp
)

target_link_libraries(typeassist_demo PRIVATE typeassist_core)

# ---- Tests ------------------------------------------------------------------
enable_testing()

add_executable(typeassist_tests
    tests/TextEngineTests.cpp
)

target_link_libraries(typeassist_tests PRIVATE typeassist_core)

add_test(NAME TextEngineTests COMMAND typeassist_tests)

add_executable(typeassist_input_planner_tests
    tests/InputPlannerTests.cpp
)

target_link_libraries(typeassist_input_planner_tests PRIVATE typeassist_platform)

if(MSVC)
    target_compile_options(typeassist_input_planner_tests PRIVATE /W4)
else()
    target_compile_options(typeassist_input_planner_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME InputPlannerTests COMMAND typeassist_input_planner_tests)

add_executable(typeassist_key_translator_tests
    tests/KeyTranslatorTests.cpp
)

target_link_libraries(typeassist_key_translator_tests PRIVATE typeassist_platform)

if(MSVC)
    target_compile_options(typeassist_key_translator_tests PRIVATE /W4)
else()
    target_compile_options(typeassist_key_translator_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME KeyTranslatorTests COMMAND typeassist_key_translator_tests)

add_executable(typeassist_input_session_tests
    tests/InputSessionTests.cpp
)

target_link_libraries(typeassist_input_session_tests PRIVATE typeassist_platform)

if(MSVC)
    target_compile_options(typeassist_input_session_tests PRIVATE /W4)
else()
    target_compile_options(typeassist_input_session_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME InputSessionTests COMMAND typeassist_input_session_tests)

add_test(NAME PlatformHeadersTest COMMAND typeassist_platform_headers)

if(WIN32)
    add_executable(typeassist_windows_character_resolver_tests
        tests/WindowsCharacterResolverTests.cpp
    )
    target_link_libraries(typeassist_windows_character_resolver_tests PRIVATE typeassist_windows)
    if(MSVC)
        target_compile_options(typeassist_windows_character_resolver_tests PRIVATE /W4)
    else()
        target_compile_options(typeassist_windows_character_resolver_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME WindowsCharacterResolverTests COMMAND typeassist_windows_character_resolver_tests)

    add_executable(typeassist_windows_message_loop_tests
        tests/WindowsMessageLoopTests.cpp
    )
    target_link_libraries(typeassist_windows_message_loop_tests PRIVATE typeassist_windows)
    if(MSVC)
        target_compile_options(typeassist_windows_message_loop_tests PRIVATE /W4)
    else()
        target_compile_options(typeassist_windows_message_loop_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME WindowsMessageLoopTests COMMAND typeassist_windows_message_loop_tests)

    add_executable(typeassist_windows_keyboard_hook_tests
        tests/WindowsKeyboardHookTests.cpp
    )
    target_link_libraries(typeassist_windows_keyboard_hook_tests PRIVATE typeassist_windows)
    if(MSVC)
        target_compile_options(typeassist_windows_keyboard_hook_tests PRIVATE /W4)
    else()
        target_compile_options(typeassist_windows_keyboard_hook_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME WindowsKeyboardHookTests COMMAND typeassist_windows_keyboard_hook_tests)
endif()