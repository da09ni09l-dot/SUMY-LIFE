#include "engine/renderer/software_scene_backend.hpp"

namespace sumy {

void SoftwareSceneBackend::update(const float deltaSeconds, const bool* keyboardState) {
    scene_.update(deltaSeconds, keyboardState);
}

void SoftwareSceneBackend::look(const float deltaX, const float deltaY) {
    scene_.look(deltaX, deltaY);
}

void SoftwareSceneBackend::render(SDL_Renderer* renderer, const int width, const int height) const {
    scene_.render(renderer, width, height);
}

} // namespace sumy
