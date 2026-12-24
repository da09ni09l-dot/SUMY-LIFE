#pragma once

#include "engine/renderer/renderer_backend.hpp"
#include "engine/renderer/scene_renderer.hpp"

namespace sumy {

// Adapter preserving the existing SDL_Renderer-based scene as the fallback.
class SoftwareSceneBackend final : public RendererBackend {
public:
    void update(float deltaSeconds, const bool* keyboardState) override;
    void look(float deltaX, float deltaY) override;
    void render(SDL_Renderer* renderer, int width, int height) const override;

private:
    SceneRenderer scene_;
};

} // namespace sumy
