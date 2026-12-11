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
# Shared types and interfaces between the core engine and platform adapters.
# Header-only for now; platform-specific adapters will link against it later.
add_library(typeassist_platform INTERFACE)

target_include_directories(typeassist_platform
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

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

add_test(NAME PlatformHeadersTest COMMAND typeassist_platform_headers)