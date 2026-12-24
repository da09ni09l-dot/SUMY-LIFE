#include "engine/application.hpp"
#include "engine/renderer/gpu_device_context.hpp"
#include "engine/renderer/software_scene_backend.hpp"
#include "engine/assets/gltf_asset_loader.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <limits>
#include <cmath>
#include <string>

namespace sumy {

Application::Application(const std::string_view title)
    : title_(title) {}

int Application::run(const bool gpuClearTest, const bool gpuTriangleTest, const bool gpuMeshTest,
                     const std::string_view gpuModelPath, const std::string_view gpuScenePath) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL initialization failed: " << SDL_GetError() << '\n';
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(title_.data(), 1280, 720, SDL_WINDOW_RESIZABLE);
    if (window == nullptr) {
        std::cerr << "Window creation failed: " << SDL_GetError() << '\n';
        SDL_Quit();
        return 1;
    }

    GpuDeviceContext gpuContext;
    bool usingGpu = false;
    const bool gpuModelTest = !gpuModelPath.empty();
    const bool gpuSceneTest = !gpuScenePath.empty();
    if (gpuClearTest || gpuTriangleTest || gpuMeshTest || gpuModelTest || gpuSceneTest) {
        usingGpu = gpuContext.initialize(window);
        if (usingGpu) {
            const char* mode = gpuSceneTest ? "GPU glTF scene test active.\n"
                : (gpuModelTest ? "GPU glTF model test active.\n"
                : (gpuMeshTest ? "GPU indexed mesh test active.\n"
                : (gpuTriangleTest ? "GPU triangle test active.\n" : "GPU clear-pass test active.\n")));
            std::cout << mode;
            if (const char* driver = gpuContext.driverName()) {
                std::cout << "SDL GPU driver: " << driver << '\n';
            }
        } else {
            std::cerr << "GPU initialization failed: " << gpuContext.lastError()
                      << "\nFalling back to the software-projected scene.\n";
        }

        if (usingGpu && (gpuMeshTest || gpuModelTest || gpuSceneTest)) {
            GltfMeshData mesh;
            GltfSceneData gpuScene;
            if (gpuSceneTest) {
                GltfAssetLoader loader;
                std::string error;
                if (!loader.loadScene(std::filesystem::path{gpuScenePath}, gpuScene, error)) {
                    std::cerr << "glTF scene load failed: " << error << '\n';
                    gpuContext.shutdown();
                    usingGpu = false;
                } else {
                    float minimum[3] = {std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
                    float maximum[3] = {-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()};
                    for (const auto& instance : gpuScene.instances) {
                        const auto& source = gpuScene.meshes[instance.meshIndex];
                        const auto& m = instance.worldTransform;
                        for (const auto& vertex : source.vertices) {
                            const float x = vertex.position[0], y = vertex.position[1], z = vertex.position[2];
                            const float p[3] = {m[0]*x + m[4]*y + m[8]*z + m[12],
                                                m[1]*x + m[5]*y + m[9]*z + m[13],
                                                m[2]*x + m[6]*y + m[10]*z + m[14]};
                            for (int axis = 0; axis < 3; ++axis) {
                                minimum[axis] = std::min(minimum[axis], p[axis]);
                                maximum[axis] = std::max(maximum[axis], p[axis]);
                            }
                        }
                    }
                    const float extent = std::max({maximum[0]-minimum[0], maximum[1]-minimum[1], maximum[2]-minimum[2]});
                    if (!(extent > 0.000001F) || !std::isfinite(extent)) {
                        std::cerr << "glTF scene has zero or invalid spatial extent\n";
                        gpuContext.shutdown();
                        usingGpu = false;
                    } else {
                        const float scale = 1.35F / extent;
                        const float center[3] = {(minimum[0]+maximum[0])*0.5F, (minimum[1]+maximum[1])*0.5F, (minimum[2]+maximum[2])*0.5F};
                        for (auto& instance : gpuScene.instances) {
                            auto& m = instance.worldTransform;
                            for (int column = 0; column < 3; ++column) {
                                m[column*4+0] *= scale;
                                m[column*4+1] *= scale;
                                m[column*4+2] *= scale;
                            }
                            for (int axis = 0; axis < 3; ++axis) m[12+axis] = (m[12+axis]-center[axis])*scale;
                        }
                        std::cout << "Loaded glTF scene: " << gpuScene.meshes.size() << " unique meshes, "
                                  << gpuScene.instances.size() << " instances.\n";
                    }
                }
            } else if (gpuModelTest) {
                GltfAssetLoader loader;
                std::string error;
                if (!loader.loadGeometry(std::filesystem::path{gpuModelPath}, mesh, error)) {
                    std::cerr << "glTF model load failed: " << error << '\n';
                    gpuContext.shutdown();
                    usingGpu = false;
                } else {
                    float minimum[3] = {mesh.vertices[0].position[0], mesh.vertices[0].position[1], mesh.vertices[0].position[2]};
                    float maximum[3] = {minimum[0], minimum[1], minimum[2]};
                    for (const auto& vertex : mesh.vertices) {
                        for (int axis = 0; axis < 3; ++axis) {
                            minimum[axis] = std::min(minimum[axis], vertex.position[axis]);
                            maximum[axis] = std::max(maximum[axis], vertex.position[axis]);
                        }
                    }
                    const float extent = std::max({maximum[0] - minimum[0],
                                                   maximum[1] - minimum[1],
                                                   maximum[2] - minimum[2]});
                    if (!(extent > 0.000001F)) {
                        std::cerr << "glTF model has zero spatial extent\n";
                        gpuContext.shutdown();
                        usingGpu = false;
                    } else {
                        const float scale = 1.35F / extent;
                        for (auto& vertex : mesh.vertices) {
                            for (int axis = 0; axis < 3; ++axis) {
                                const float center = (minimum[axis] + maximum[axis]) * 0.5F;
                                vertex.position[axis] = (vertex.position[axis] - center) * scale;
                            }
                        }
                        std::cout << "Loaded glTF geometry: " << mesh.vertices.size()
                                  << " vertices, " << mesh.indices.size() << " indices.\n";
                    }
                }
            } else {
                mesh.vertices.resize(3);
                mesh.indices = {0, 1, 2};
                mesh.vertices[0].position[0] = 0.0F;
                mesh.vertices[0].position[1] = -0.62F;
                mesh.vertices[0].position[2] = 0.35F;
                mesh.vertices[1].position[0] = 0.62F;
                mesh.vertices[1].position[1] = 0.52F;
                mesh.vertices[1].position[2] = 0.35F;
                mesh.vertices[2].position[0] = -0.62F;
                mesh.vertices[2].position[1] = 0.52F;
                mesh.vertices[2].position[2] = 0.35F;
                for (auto& vertex : mesh.vertices) {
                    vertex.normal[0] = 0.0F;
                    vertex.normal[1] = 0.0F;
                    vertex.normal[2] = 1.0F;
                }
            }

            if (usingGpu && (gpuSceneTest ? !gpuContext.uploadScene(gpuScene) : !gpuContext.uploadMesh(mesh))) {
                std::cerr << "GPU mesh upload failed: " << gpuContext.lastError()
                          << "\nFalling back to the software-projected scene.\n";
                gpuContext.shutdown();
                usingGpu = false;
            }
        }
    }

    SDL_Renderer* renderer = nullptr;
    if (!usingGpu) {
        renderer = SDL_CreateRenderer(window, nullptr);
        if (renderer == nullptr) {
            std::cerr << "Renderer creation failed: " << SDL_GetError() << '\n';
            gpuContext.shutdown();
            SDL_DestroyWindow(window);
            SDL_Quit();
            return 1;
        }
        SDL_SetRenderVSync(renderer, 1);
    }

    if (!SDL_SetWindowRelativeMouseMode(window, true)) {
        std::cerr << "Relative mouse mode unavailable: " << SDL_GetError() << '\n';
    }
    std::cout << "SUMY-LIFE prototype. WASD move, mouse look (arrows/QE fallback), Space/Ctrl fly, Escape quit.\n";

    SoftwareSceneBackend softwareBackend;
    RendererBackend& scene = softwareBackend;
    bool running = true;
    auto previousFrame = std::chrono::steady_clock::now();
    auto fpsStart = previousFrame;
    unsigned int frames = 0;

    while (running) {
        SDL_Event event{};
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            } else if (event.type == SDL_EVENT_MOUSE_MOTION) {
                scene.look(event.motion.xrel, event.motion.yrel);
            } else if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) {
                running = false;
            }
        }

        const auto now = std::chrono::steady_clock::now();
        const float deltaSeconds = std::chrono::duration<float>(now - previousFrame).count();
        previousFrame = now;
        scene.update(deltaSeconds, SDL_GetKeyboardState(nullptr));

        int width = 0;
        int height = 0;
        SDL_GetWindowSizeInPixels(window, &width, &height);
        if (usingGpu) {
            const bool gpuFrameOk = gpuSceneTest
                ? gpuContext.renderSceneFrame(0.055F, 0.075F, 0.105F,
                    height > 0 ? static_cast<float>(width) / static_cast<float>(height) : (16.0F / 9.0F))
                : ((gpuMeshTest || gpuModelTest)
                    ? gpuContext.renderMeshFrame(0.055F, 0.075F, 0.105F,
                        height > 0 ? static_cast<float>(width) / static_cast<float>(height) : (16.0F / 9.0F))
                    : (gpuTriangleTest
                        ? gpuContext.renderTriangleFrame(0.055F, 0.075F, 0.105F)
                        : gpuContext.renderClearFrame(0.055F, 0.075F, 0.105F)));
            if (!gpuFrameOk) {
                std::cerr << "GPU frame failed: " << gpuContext.lastError()
                          << "\nSwitching to the software-projected scene.\n";
                gpuContext.shutdown();
                renderer = SDL_CreateRenderer(window, nullptr);
                if (renderer == nullptr) {
                    std::cerr << "Software fallback creation failed: " << SDL_GetError() << '\n';
                    running = false;
                } else {
                    SDL_SetRenderVSync(renderer, 1);
                    usingGpu = false;
                }
            }
        } else if (renderer != nullptr) {
            scene.render(renderer, width, height);
        }
        ++frames;

        const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - fpsStart);
        if (elapsed.count() >= 1) {
            const auto fps = frames / static_cast<unsigned int>(elapsed.count());
            const std::string mode = usingGpu
                ? (gpuSceneTest ? "GPU glTF scene test" : (gpuModelTest ? "GPU glTF model test" : (gpuMeshTest ? "GPU indexed mesh test"
                    : (gpuTriangleTest ? "GPU triangle test" : "GPU clear test"))))
                : "software 3D scene";
            const std::string windowTitle = std::string(title_) + " | " + mode + " | FPS: " + std::to_string(fps);
            SDL_SetWindowTitle(window, windowTitle.c_str());
            frames = 0;
            fpsStart = now;
        }
    }

    if (renderer != nullptr) SDL_DestroyRenderer(renderer);
    gpuContext.shutdown();
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

} // namespace sumy
