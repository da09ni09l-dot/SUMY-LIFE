#include "engine/renderer/scene_renderer.hpp"

#include <algorithm>
#include <array>

namespace sumy {
namespace {

void set_color(SDL_Renderer* renderer, const SDL_Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
}

void fill_rect(SDL_Renderer* renderer, const float x, const float y,
               const float w, const float h, const SDL_Color color) {
    set_color(renderer, color);
    const SDL_FRect rect{x, y, w, h};
    SDL_RenderFillRect(renderer, &rect);
}

} // namespace

void SceneRenderer::render(SDL_Renderer* renderer, const int width, const int height) const {
    if (renderer == nullptr || width <= 0 || height <= 0) {
        return;
    }

    // Temporary 2D scene: a visual placeholder while the 3D renderer is developed.
    set_color(renderer, SDL_Color{112, 164, 194, 255});
    SDL_RenderClear(renderer);

    const float w = static_cast<float>(width);
    const float h = static_cast<float>(height);
    const float horizon = h * 0.56F;

    fill_rect(renderer, 0.0F, horizon, w, h - horizon, SDL_Color{92, 112, 83, 255});

    // Distant skyline.
    struct Building { float x; float width; float height; };
    const std::array<Building, 8> buildings{{
        {0.04F, 0.09F, 0.24F}, {0.15F, 0.08F, 0.31F},
        {0.25F, 0.11F, 0.21F}, {0.39F, 0.09F, 0.36F},
        {0.51F, 0.10F, 0.27F}, {0.63F, 0.08F, 0.33F},
        {0.73F, 0.11F, 0.23F}, {0.87F, 0.09F, 0.30F}
    }};

    for (std::size_t i = 0; i < buildings.size(); ++i) {
        const auto& b = buildings[i];
        const float bw = b.width * w;
        const float bh = b.height * h;
        const float bx = b.x * w;
        const float by = horizon - bh;
        const SDL_Color facade = (i % 2 == 0)
            ? SDL_Color{174, 164, 145, 255}
            : SDL_Color{137, 151, 153, 255};
        fill_rect(renderer, bx, by, bw, bh, facade);

        const float windowW = std::max(3.0F, bw * 0.12F);
        const float windowH = std::max(4.0F, bh * 0.07F);
        for (float wy = by + windowH; wy + windowH < horizon - 4.0F; wy += windowH * 2.1F) {
            for (float wx = bx + windowW; wx + windowW < bx + bw - 2.0F; wx += windowW * 2.0F) {
                fill_rect(renderer, wx, wy, windowW, windowH, SDL_Color{220, 211, 166, 255});
            }
        }
    }

    // Foreground street and sidewalks.
    fill_rect(renderer, 0.0F, h * 0.78F, w, h * 0.22F, SDL_Color{61, 65, 68, 255});
    fill_rect(renderer, 0.0F, h * 0.76F, w, h * 0.025F, SDL_Color{174, 171, 157, 255});
    fill_rect(renderer, 0.0F, h * 0.975F, w, h * 0.025F, SDL_Color{174, 171, 157, 255});

    // Road markings.
    const float dashW = std::max(24.0F, w * 0.055F);
    const float dashH = std::max(2.0F, h * 0.004F);
    for (float x = w * 0.06F; x < w; x += dashW * 1.8F) {
        fill_rect(renderer, x, h * 0.88F, dashW, dashH, SDL_Color{225, 218, 183, 255});
    }

    SDL_RenderPresent(renderer);
}

} // namespace sumy
