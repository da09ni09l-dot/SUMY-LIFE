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

# stb_image is pinned to a known revision and used only for CPU-side glTF image decoding.
FetchContent_Declare(
    stb_image
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG 013ac3beddff3dbffafd5177e7972067cd2b5083
    GIT_SHALLOW TRUE
)
FetchContent_GetProperties(stb_image)
if(NOT stb_image_POPULATED)
    FetchContent_Populate(stb_image)
endif()

# cgltf is a small, single-header glTF 2.0 parser used by the world asset pipeline.
FetchContent_Declare(
    cgltf
    GIT_REPOSITORY https://github.com/jkuhlmann/cgltf.git
    GIT_TAG v1.15
    GIT_SHALLOW TRUE
)
FetchContent_GetProperties(cgltf)
if(NOT cgltf_POPULATED)
    FetchContent_Populate(cgltf)
endif()

add_executable(sumy_life
    src/main.cpp
    engine/application.cpp
    engine/renderer/scene_renderer.cpp
    engine/renderer/software_scene_backend.cpp
    engine/renderer/gpu_device_context.cpp
    engine/assets/gltf_asset_loader.cpp
    engine/assets/image_decoder.cpp
)

target_include_directories(sumy_life PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${cgltf_SOURCE_DIR} ${stb_image_SOURCE_DIR})
target_link_libraries(sumy_life PRIVATE SDL3::SDL3-static)

include(CTest)
if(BUILD_TESTING)
    add_executable(sumy_asset_tests
        tests/gltf_asset_loader_tests.cpp
        engine/assets/gltf_asset_loader.cpp
        engine/assets/image_decoder.cpp
    )
    target_include_directories(sumy_asset_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${cgltf_SOURCE_DIR}
        ${stb_image_SOURCE_DIR}
    )
    if(MSVC)
        target_compile_options(sumy_asset_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(sumy_asset_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME gltf_asset_loader_geometry COMMAND sumy_asset_tests)
endif()

if(MSVC)
    target_compile_options(sumy_life PRIVATE /W4 /permissive-)
else()
    target_compile_options(sumy_life PRIVATE -Wall -Wextra -Wpedantic)
endif()

message(STATUS "Configuring SUMY-LIFE ${PROJECT_VERSION}")
message(STATUS "C++ standard: C++20")
message(STATUS "SDL3: release-3.2.10")


# Compile the first GPU shaders for the SDL GPU backends when DXC is available.
# The software renderer remains buildable without a shader compiler.
find_program(DXC_EXECUTABLE NAMES dxc)
if(DXC_EXECUTABLE)
    set(SUMY_SHADER_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/shaders")
    set(SUMY_SHADER_OUTPUTS)
    foreach(SHADER_STAGE IN ITEMS vert frag)
        if(SHADER_STAGE STREQUAL "vert")
            set(SHADER_PROFILE vs_6_0)
        else()
            set(SHADER_PROFILE ps_6_0)
        endif()
        set(SHADER_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/triangle.${SHADER_STAGE}.hlsl")
        set(DXIL_OUTPUT "${SUMY_SHADER_OUTPUT_DIR}/triangle.${SHADER_STAGE}.dxil")
        set(SPIRV_OUTPUT "${SUMY_SHADER_OUTPUT_DIR}/triangle.${SHADER_STAGE}.spv")
        add_custom_command(
            OUTPUT "${DXIL_OUTPUT}" "${SPIRV_OUTPUT}"
            COMMAND ${CMAKE_COMMAND} -E make_directory "${SUMY_SHADER_OUTPUT_DIR}"
            COMMAND "${DXC_EXECUTABLE}" -E main -T ${SHADER_PROFILE} -Fo "${DXIL_OUTPUT}" "${SHADER_SOURCE}"
            COMMAND "${DXC_EXECUTABLE}" -spirv -fspv-target-env=vulkan1.0 -E main -T ${SHADER_PROFILE} -Fo "${SPIRV_OUTPUT}" "${SHADER_SOURCE}"
            DEPENDS "${SHADER_SOURCE}"
            VERBATIM
            COMMENT "Compiling ${SHADER_STAGE} shader to DXIL and SPIR-V"
        )
        list(APPEND SUMY_SHADER_OUTPUTS "${DXIL_OUTPUT}" "${SPIRV_OUTPUT}")
    endforeach()

    foreach(SHADER_STAGE IN ITEMS vert frag)
        if(SHADER_STAGE STREQUAL "vert")
            set(SHADER_PROFILE vs_6_0)
        else()
            set(SHADER_PROFILE ps_6_0)
        endif()
        set(SHADER_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/mesh.${SHADER_STAGE}.hlsl")
        set(DXIL_OUTPUT "${SUMY_SHADER_OUTPUT_DIR}/mesh.${SHADER_STAGE}.dxil")
        set(SPIRV_OUTPUT "${SUMY_SHADER_OUTPUT_DIR}/mesh.${SHADER_STAGE}.spv")
        add_custom_command(
            OUTPUT "${DXIL_OUTPUT}" "${SPIRV_OUTPUT}"
            COMMAND ${CMAKE_COMMAND} -E make_directory "${SUMY_SHADER_OUTPUT_DIR}"
            COMMAND "${DXC_EXECUTABLE}" -E main -T ${SHADER_PROFILE} -Fo "${DXIL_OUTPUT}" "${SHADER_SOURCE}"
            COMMAND "${DXC_EXECUTABLE}" -spirv -fspv-target-env=vulkan1.0 -E main -T ${SHADER_PROFILE} -Fo "${SPIRV_OUTPUT}" "${SHADER_SOURCE}"
            DEPENDS "${SHADER_SOURCE}"
            VERBATIM
            COMMENT "Compiling mesh ${SHADER_STAGE} shader to DXIL and SPIR-V"
        )
        list(APPEND SUMY_SHADER_OUTPUTS "${DXIL_OUTPUT}" "${SPIRV_OUTPUT}")
    endforeach()

    add_custom_target(sumy_shaders ALL DEPENDS ${SUMY_SHADER_OUTPUTS})
    add_dependencies(sumy_life sumy_shaders)
    add_custom_command(TARGET sumy_life POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${SUMY_SHADER_OUTPUT_DIR}"
            "$<TARGET_FILE_DIR:sumy_life>/shaders"
    )
    message(STATUS "DXC found: GPU shaders will be compiled for Direct3D 12 and Vulkan")
else()
    message(STATUS "DXC not found: GPU shader assets will be skipped; software renderer remains available")
endif()
