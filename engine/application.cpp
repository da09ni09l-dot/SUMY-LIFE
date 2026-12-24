#include "engine/application.hpp"
#include "engine/renderer/scene_renderer.hpp"

#include <SDL3/SDL.h>

#include <chrono>
#include <iostream>
#include <string>

namespace sumy {

Application::Application(const std::string_view title)
    : title_(title) {}

int Application::run() {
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

    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (renderer == nullptr) {
        std::cerr << "Renderer creation failed: " << SDL_GetError() << '\n';
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_SetRenderVSync(renderer, 1);
    if (!SDL_SetWindowRelativeMouseMode(window, true)) {
        std::cerr << "Relative mouse mode unavailable: " << SDL_GetError() << '.\\n';
    }
    std::cout << "SUMY-LIFE prototype. WASD move, mouse look (arrows/QE fallback), Space/Ctrl fly, Escape quit.\\n";
    std::cout << "SUMY-LIFE prototype. WASD move, arrows/QE look, Space/Ctrl fly, Escape quit.\n";

    SceneRenderer scene;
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
        scene.render(renderer, width, height);
        ++frames;

        const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - fpsStart);
        if (elapsed.count() >= 1) {
            const auto fps = frames / static_cast<unsigned int>(elapsed.count());
            const std::string windowTitle = std::string(title_) + " | 3D city prototype | FPS: " + std::to_string(fps);
            SDL_SetWindowTitle(window, windowTitle.c_str());
            frames = 0;
            fpsStart = now;
        }
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

} // namespace sumy
