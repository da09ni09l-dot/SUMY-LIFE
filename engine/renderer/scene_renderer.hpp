#pragma once

#include <SDL3/SDL.h>

namespace sumy {

class SceneRenderer final {
public:
    void update(float deltaSeconds, const bool* keyboardState);
    void look(float deltaX, float deltaY);
    void render(SDL_Renderer* renderer, int width, int height) const;

private:
    float cameraX_{0.0F};
    float cameraY_{1.8F};
    float cameraZ_{-9.0F};
    float yaw_{0.0F};
    float pitch_{-0.06F};
};

} // namespace sumy
