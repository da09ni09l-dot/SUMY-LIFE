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

struct GltfPrimitiveRange {
    std::uint32_t firstIndex{};
    std::uint32_t indexCount{};
    std::int32_t materialIndex{-1};
};

struct GltfMeshData {
    std::vector<GltfVertex> vertices;
    std::vector<std::uint32_t> indices;
    std::vector<GltfPrimitiveRange> primitives;
};

struct GltfImageData {
    std::string mimeType;
    std::string sourceUri;
    std::vector<std::uint8_t> encodedBytes;
    bool linearData{false};
};

struct GltfMaterial {
    float baseColorFactor[4]{1.0F, 1.0F, 1.0F, 1.0F};
    float metallicFactor{1.0F};
    float roughnessFactor{1.0F};
    // Index into GltfSceneData::images; -1 means no base-color image.
    std::int32_t baseColorImageIndex{-1};
    // Index into GltfSceneData::images; -1 means no tangent-space normal map.
    std::int32_t normalImageIndex{-1};
    float normalTextureScale{1.0F};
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
    std::vector<GltfMaterial> materials;
    std::vector<GltfImageData> images;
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
