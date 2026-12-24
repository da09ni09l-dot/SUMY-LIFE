#pragma once

#include <SDL3/SDL.h>

namespace sumy {

// Rendering contract consumed by the application loop. Concrete backends own
// scene-specific rendering while the application owns the SDL window/events.
class RendererBackend {
public:
    virtual ~RendererBackend() = default;

    virtual void update(float deltaSeconds, const bool* keyboardState) = 0;
    virtual void look(float deltaX, float deltaY) = 0;
    virtual void render(SDL_Renderer* renderer, int width, int height) const = 0;
};

} // namespace sumy
