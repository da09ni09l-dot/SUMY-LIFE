#define CGLTF_IMPLEMENTATION
#include <cgltf.h>

#include "engine/assets/gltf_asset_loader.hpp"

namespace sumy {

bool GltfAssetLoader::inspect(const std::filesystem::path& path,
                              GltfAssetInfo& info, std::string& error) const {
    info = {};
    error.clear();

    const std::string nativePath = path.string();
    cgltf_options options{};
    cgltf_data* data = nullptr;

    const cgltf_result parsed = cgltf_parse_file(&options, nativePath.c_str(), &data);
    if (parsed != cgltf_result_success || data == nullptr) {
        error = "Unable to parse glTF file (cgltf result " +
                std::to_string(static_cast<int>(parsed)) + ")";
        return false;
    }

    const cgltf_result buffers = cgltf_load_buffers(&options, data, nativePath.c_str());
    if (buffers != cgltf_result_success) {
        error = "Unable to load glTF buffers (cgltf result " +
                std::to_string(static_cast<int>(buffers)) + ")";
        cgltf_free(data);
        return false;
    }

    const cgltf_result validation = cgltf_validate(data);
    if (validation != cgltf_result_success) {
        error = "glTF validation failed (cgltf result " +
                std::to_string(static_cast<int>(validation)) + ")";
        cgltf_free(data);
        return false;
    }

    info.meshCount = data->meshes_count;
    info.nodeCount = data->nodes_count;
    info.materialCount = data->materials_count;
    cgltf_free(data);
    return true;
}

} // namespace sumy
