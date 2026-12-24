#pragma once

#include <cstddef>
#include <filesystem>
#include <string>

namespace sumy {

struct GltfAssetInfo {
    std::size_t meshCount{};
    std::size_t nodeCount{};
    std::size_t materialCount{};
};

// Parses and validates a glTF 2.0 asset, including its external/data buffers.
// This initial stage reports asset structure; GPU upload and scene instancing
// are intentionally handled by later world-pipeline tasks.
class GltfAssetLoader final {
public:
    bool inspect(const std::filesystem::path& path, GltfAssetInfo& info,
                 std::string& error) const;
};

} // namespace sumy
