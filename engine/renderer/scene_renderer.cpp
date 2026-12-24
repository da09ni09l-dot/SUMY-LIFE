#include "engine/renderer/scene_renderer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace sumy {
namespace {

struct Vec3 { float x; float y; float z; };
struct Triangle {
    std::array<Vec3, 3> points;
    SDL_Color color;
};

struct ProjectedTriangle {
    std::array<SDL_FPoint, 3> points;
    float depth;
    SDL_Color color;
};

Vec3 subtract(const Vec3 a, const Vec3 b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

void addBox(std::vector<Triangle>& out, const Vec3 center, const Vec3 size,
            const SDL_Color base) {
    const float x0 = center.x - size.x * 0.5F;
    const float x1 = center.x + size.x * 0.5F;
    const float y0 = center.y;
    const float y1 = center.y + size.y;
    const float z0 = center.z - size.z * 0.5F;
    const float z1 = center.z + size.z * 0.5F;

    const std::array<Vec3, 8> v{{
        {x0,y0,z0},{x1,y0,z0},{x1,y1,z0},{x0,y1,z0},
        {x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1}
    }};
    const std::array<std::array<int, 4>, 6> faces{{
        {{0,1,2,3}}, {{5,4,7,6}}, {{4,0,3,7}},
        {{1,5,6,2}}, {{3,2,6,7}}, {{4,5,1,0}}
    }};
    const std::array<float, 6> shade{{0.72F,0.92F,0.78F,0.84F,1.0F,0.58F}};

    for (std::size_t i = 0; i < faces.size(); ++i) {
        const auto& f = faces[i];
        SDL_Color c{
            static_cast<Uint8>(static_cast<float>(base.r) * shade[i]),
            static_cast<Uint8>(static_cast<float>(base.g) * shade[i]),
            static_cast<Uint8>(static_cast<float>(base.b) * shade[i]),
            255
        };
        out.push_back({{{v[f[0]],v[f[1]],v[f[2]]}},c});
        out.push_back({{{v[f[0]],v[f[2]],v[f[3]]}},c});
    }
}

std::vector<Triangle> makeCityScene() {
    std::vector<Triangle> triangles;
    triangles.reserve(500);

    // Ground and a broad two-way street.
    addBox(triangles, {0.0F,-0.18F,18.0F}, {70.0F,0.30F,100.0F}, {93,119,83,255});
    addBox(triangles, {0.0F,-0.015F,18.0F}, {7.4F,0.035F,100.0F}, {57,62,66,255});
    addBox(triangles, {-4.0F,0.0F,18.0F}, {0.8F,0.08F,100.0F}, {164,158,143,255});
    addBox(triangles, {4.0F,0.0F,18.0F}, {0.8F,0.08F,100.0F}, {164,158,143,255});

    // Continuous pedestrian sidewalks beside the curbs.
    addBox(triangles, {-5.25F,0.015F,18.0F}, {1.7F,0.12F,100.0F}, {158,155,145,255});
    addBox(triangles, {5.25F,0.015F,18.0F}, {1.7F,0.12F,100.0F}, {158,155,145,255});

    // A small cross street creates the first simple four-way junction.
    addBox(triangles, {0.0F,-0.005F,-3.0F}, {70.0F,0.035F,7.4F}, {57,62,66,255});
    addBox(triangles, {0.0F,0.0F,-7.0F}, {70.0F,0.08F,0.8F}, {164,158,143,255});
    addBox(triangles, {0.0F,0.0F,1.0F}, {70.0F,0.08F,0.8F}, {164,158,143,255});
    for (int x = -32; x < 35; x += 8) {
        addBox(triangles, {static_cast<float>(x),0.012F,-3.0F}, {3.4F,0.025F,0.16F}, {224,215,179,255});
    }

    // Simple zebra crossings at the approaches to the junction.
    for (int stripe = 0; stripe < 7; ++stripe) {
        const float x = -2.7F + static_cast<float>(stripe) * 0.9F;
        addBox(triangles, {x,0.025F,-7.45F}, {0.48F,0.025F,0.72F}, {224,224,211,255});
        addBox(triangles, {x,0.025F,1.45F}, {0.48F,0.025F,0.72F}, {224,224,211,255});
    }

    for (int z = -8; z < 65; z += 8) {
        addBox(triangles, {0.0F,0.012F,static_cast<float>(z)}, {0.16F,0.025F,3.4F}, {224,215,179,255});
    }

    // Apartment blocks and smaller buildings lining the avenue.
    const std::array<float, 6> positions{{2.5F,12.0F,22.0F,33.0F,44.0F,55.0F}};
    for (std::size_t i = 0; i < positions.size(); ++i) {
        const float z = positions[i];
        const float height = (i % 2 == 0) ? 8.0F : 11.0F;
        const SDL_Color facade = (i % 3 == 0)
            ? SDL_Color{184,171,145,255}
            : ((i % 3 == 1) ? SDL_Color{145,158,158,255} : SDL_Color{174,157,139,255});
        addBox(triangles, {-7.0F,0.0F,z}, {5.0F,height,6.0F}, facade);
        addBox(triangles, {7.0F,0.0F,z + 4.0F}, {5.0F,height + 1.5F,6.0F}, facade);

        // Recessed-looking dark entrance doors on the street-facing ground floors.
        addBox(triangles, {-7.0F,0.0F,z + 3.085F}, {0.95F,1.9F,0.09F}, {72,65,57,255});
        addBox(triangles, {7.0F,0.0F,z + 0.915F}, {0.95F,1.9F,0.09F}, {72,65,57,255});

        // Simple window bands on the street-facing walls.
        for (int floor = 1; floor < static_cast<int>(height / 2.0F); ++floor) {
            for (int window = 0; window < 3; ++window) {
                const float wx = -8.5F + static_cast<float>(window) * 1.45F;
                addBox(triangles, {wx,static_cast<float>(floor) * 2.0F,z + 3.035F},
                       {0.62F,0.85F,0.07F}, {76,111,129,255});
                const float rx = 5.5F + static_cast<float>(window) * 1.45F;
                addBox(triangles, {rx,static_cast<float>(floor) * 2.0F,z + 0.965F},
                       {0.62F,0.85F,0.07F}, {76,111,129,255});
            }
        }
    }

    // Low-rise houses closer to the road, to vary the skyline.
    for (int i = 0; i < 5; ++i) {
        const float z = 6.0F + static_cast<float>(i) * 10.0F;
        addBox(triangles, {-11.5F,0.0F,z}, {3.0F,3.2F,4.0F}, {174,132,104,255});
        addBox(triangles, {11.5F,0.0F,z + 4.0F}, {3.0F,3.8F,4.0F}, {177,150,117,255});
    }
    return triangles;
}

} // namespace

void SceneRenderer::look(const float deltaX, const float deltaY) {
    constexpr float sensitivity = 0.0025F;
    yaw_ += deltaX * sensitivity;
    pitch_ = std::clamp(pitch_ - deltaY * sensitivity, -0.45F, 0.35F);
}

void SceneRenderer::update(const float deltaSeconds, const bool* keys) {
    if (keys == nullptr) return;
    const float moveSpeed = 7.0F * std::clamp(deltaSeconds, 0.0F, 0.05F);
    const float turnSpeed = 1.35F * std::clamp(deltaSeconds, 0.0F, 0.05F);

    if (keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_Q]) yaw_ -= turnSpeed;
    if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_E]) yaw_ += turnSpeed;
    if (keys[SDL_SCANCODE_UP]) pitch_ = std::min(0.35F, pitch_ + turnSpeed * 0.5F);
    if (keys[SDL_SCANCODE_DOWN]) pitch_ = std::max(-0.45F, pitch_ - turnSpeed * 0.5F);

    const float forwardX = std::sin(yaw_);
    const float forwardZ = std::cos(yaw_);
    const float rightX = std::cos(yaw_);
    const float rightZ = -std::sin(yaw_);

    if (keys[SDL_SCANCODE_W]) { cameraX_ += forwardX * moveSpeed; cameraZ_ += forwardZ * moveSpeed; }
    if (keys[SDL_SCANCODE_S]) { cameraX_ -= forwardX * moveSpeed; cameraZ_ -= forwardZ * moveSpeed; }
    if (keys[SDL_SCANCODE_A]) { cameraX_ -= rightX * moveSpeed; cameraZ_ -= rightZ * moveSpeed; }
    if (keys[SDL_SCANCODE_D]) { cameraX_ += rightX * moveSpeed; cameraZ_ += rightZ * moveSpeed; }
    if (keys[SDL_SCANCODE_SPACE]) cameraY_ += moveSpeed;
    if (keys[SDL_SCANCODE_LCTRL]) cameraY_ = std::max(0.5F, cameraY_ - moveSpeed);
}

void SceneRenderer::render(SDL_Renderer* renderer, const int width, const int height) const {
    if (renderer == nullptr || width <= 0 || height <= 0) return;

    SDL_SetRenderDrawColor(renderer, 116, 169, 199, 255);
    SDL_RenderClear(renderer);

    static const std::vector<Triangle> world = makeCityScene();
    std::vector<ProjectedTriangle> visible;
    visible.reserve(world.size());

    const float cy = std::cos(yaw_);
    const float sy = std::sin(yaw_);
    const float cp = std::cos(pitch_);
    const float sp = std::sin(pitch_);
    const float focal = static_cast<float>(height) * 0.92F;
    const float nearPlane = 0.18F;

    for (const Triangle& triangle : world) {
        ProjectedTriangle projected{};
        float depthSum = 0.0F;
        bool clipped = false;

        for (std::size_t i = 0; i < 3; ++i) {
            const Vec3 relative = subtract(triangle.points[i], {cameraX_,cameraY_,cameraZ_});
            const float xYaw = relative.x * cy - relative.z * sy;
            const float zYaw = relative.x * sy + relative.z * cy;
            const float yPitch = relative.y * cp - zYaw * sp;
            const float zPitch = relative.y * sp + zYaw * cp;
            if (zPitch <= nearPlane) { clipped = true; break; }

            projected.points[i] = {
                static_cast<float>(width) * 0.5F + xYaw * focal / zPitch,
                static_cast<float>(height) * 0.5F - yPitch * focal / zPitch
            };
            depthSum += zPitch;
        }
        if (clipped) continue;
        projected.depth = depthSum / 3.0F;
        projected.color = triangle.color;
        visible.push_back(projected);
    }

    std::sort(visible.begin(), visible.end(),
        [](const ProjectedTriangle& a, const ProjectedTriangle& b) {
            return a.depth > b.depth;
        });

    std::vector<SDL_Vertex> vertices;
    std::vector<int> indices;
    vertices.reserve(visible.size() * 3);
    indices.reserve(visible.size() * 3);

    for (const auto& triangle : visible) {
        const int first = static_cast<int>(vertices.size());
        for (const auto& point : triangle.points) {
            const SDL_FColor vertexColor{
                static_cast<float>(triangle.color.r) / 255.0F,
                static_cast<float>(triangle.color.g) / 255.0F,
                static_cast<float>(triangle.color.b) / 255.0F,
                static_cast<float>(triangle.color.a) / 255.0F
            };
            vertices.push_back(SDL_Vertex{point, vertexColor, {0.0F, 0.0F}});
        }
        indices.push_back(first);
        indices.push_back(first + 1);
        indices.push_back(first + 2);
    }

    if (!vertices.empty()) {
        SDL_RenderGeometry(renderer, nullptr, vertices.data(),
            static_cast<int>(vertices.size()), indices.data(),
            static_cast<int>(indices.size()));
    }
    SDL_RenderPresent(renderer);
}

} // namespace sumy
