#pragma once

#include <SDL3/SDL.h>

namespace sumy {

class SceneRenderer final {
public:
    void render(SDL_Renderer* renderer, int width, int height) const;
};

} // namespace sumy
