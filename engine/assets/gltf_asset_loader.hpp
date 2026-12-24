#pragma once

#include <cstddef>
#include <cstdint>
#include <array>
#include <filesystem>
#include <string>
#include <vector>

namespace sumy {

struct GltfAssetInfo {
    std::size_t meshCount{};
    std::size_t nodeCount{};
    std::size_t materialCount{};
};

struct GltfVertex {
    float position[3]{};
    float normal[3]{0.0F, 1.0F, 0.0F};
    float texcoord[2]{};
};

struct GltfMeshData {
    std::vector<GltfVertex> vertices;
    std::vector<std::uint32_t> indices;
};

// A scene instance references shared geometry and carries its own glTF world transform.
// Matrices use glTF's column-major 4x4 layout.
struct GltfMeshInstance {
    std::uint32_t meshIndex{};
    std::array<float, 16> worldTransform{};
};

struct GltfSceneData {
    std::vector<GltfMeshData> meshes;
    std::vector<GltfMeshInstance> instances;
};

// Reads glTF 2.0 geometry once per source mesh. Scene instances retain transforms
// separately so repeated nodes do not duplicate CPU vertex/index data.
class GltfAssetLoader final {
public:
    bool inspect(const std::filesystem::path& path, GltfAssetInfo& info,
                 std::string& error) const;
    bool loadScene(const std::filesystem::path& path, GltfSceneData& scene,
                   std::string& error) const;

    // Compatibility helper: flattens the selected scene into world-space geometry.
    bool loadGeometry(const std::filesystem::path& path, GltfMeshData& mesh,
                      std::string& error) const;
};

} // namespace sumy
