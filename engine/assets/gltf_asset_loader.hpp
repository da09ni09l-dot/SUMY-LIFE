#pragma once

#include <cstddef>
#include <cstdint>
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

// Reads glTF 2.0 triangle geometry into CPU-side vertex/index arrays.
// GPU upload and scene instancing are handled by subsequent renderer tasks.
class GltfAssetLoader final {
public:
    bool inspect(const std::filesystem::path& path, GltfAssetInfo& info,
                 std::string& error) const;
    bool loadGeometry(const std::filesystem::path& path, GltfMeshData& mesh,
                      std::string& error) const;
};

} // namespace sumy
