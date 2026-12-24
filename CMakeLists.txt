cmake_minimum_required(VERSION 3.20)

project(SUMY_LIFE VERSION 0.2.0 DESCRIPTION "Open-world life simulator set in Sumy, Ukraine" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
set(SDL_SHARED OFF CACHE BOOL "Build SDL as a shared library" FORCE)
set(SDL_STATIC ON CACHE BOOL "Build SDL as a static library" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "Build SDL test library" FORCE)
set(SDL_TESTS OFF CACHE BOOL "Build SDL tests" FORCE)
FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-3.2.10
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(SDL3)

add_executable(sumy_life
    src/main.cpp
    engine/application.cpp
    engine/renderer/scene_renderer.cpp
    engine/renderer/software_scene_backend.cpp
    engine/renderer/gpu_device_context.cpp
)

target_include_directories(sumy_life PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(sumy_life PRIVATE SDL3::SDL3-static)

if(MSVC)
    target_compile_options(sumy_life PRIVATE /W4 /permissive-)
else()
    target_compile_options(sumy_life PRIVATE -Wall -Wextra -Wpedantic)
endif()

message(STATUS "Configuring SUMY-LIFE ${PROJECT_VERSION}")
message(STATUS "C++ standard: C++20")
message(STATUS "SDL3: release-3.2.10")
