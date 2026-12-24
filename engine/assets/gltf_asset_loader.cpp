#define CGLTF_IMPLEMENTATION
#include <cgltf.h>

#include "engine/assets/gltf_asset_loader.hpp"

#include <cmath>
#include <limits>

namespace sumy {
namespace {

struct ParsedAsset {
    cgltf_data* data{nullptr};
    ~ParsedAsset() { if (data != nullptr) cgltf_free(data); }
    ParsedAsset() = default;
    ParsedAsset(const ParsedAsset&) = delete;
    ParsedAsset& operator=(const ParsedAsset&) = delete;
};

bool parseAsset(const std::filesystem::path& path, ParsedAsset& asset,
                std::string& error) {
    const std::string nativePath = path.string();
    cgltf_options options{};
    const cgltf_result parsed = cgltf_parse_file(&options, nativePath.c_str(), &asset.data);
    if (parsed != cgltf_result_success || asset.data == nullptr) {
        error = "Unable to parse glTF file (cgltf result " +
                std::to_string(static_cast<int>(parsed)) + ")";
        return false;
    }
    const cgltf_result buffers = cgltf_load_buffers(&options, asset.data, nativePath.c_str());
    if (buffers != cgltf_result_success) {
        error = "Unable to load glTF buffers (cgltf result " +
                std::to_string(static_cast<int>(buffers)) + ")";
        return false;
    }
    const cgltf_result validation = cgltf_validate(asset.data);
    if (validation != cgltf_result_success) {
        error = "glTF validation failed (cgltf result " +
                std::to_string(static_cast<int>(validation)) + ")";
        return false;
    }
    return true;
}

bool finiteVertex(const GltfVertex& vertex) {
    for (const float value : vertex.position) if (!std::isfinite(value)) return false;
    for (const float value : vertex.normal) if (!std::isfinite(value)) return false;
    for (const float value : vertex.texcoord) if (!std::isfinite(value)) return false;
    return true;
}

} // namespace

bool GltfAssetLoader::inspect(const std::filesystem::path& path,
                              GltfAssetInfo& info, std::string& error) const {
    info = {};
    error.clear();
    ParsedAsset asset;
    if (!parseAsset(path, asset, error)) return false;
    info.meshCount = asset.data->meshes_count;
    info.nodeCount = asset.data->nodes_count;
    info.materialCount = asset.data->materials_count;
    return true;
}

bool GltfAssetLoader::loadGeometry(const std::filesystem::path& path,
                                   GltfMeshData& mesh, std::string& error) const {
    mesh = {};
    error.clear();
    ParsedAsset asset;
    if (!parseAsset(path, asset, error)) return false;

    for (cgltf_size meshIndex = 0; meshIndex < asset.data->meshes_count; ++meshIndex) {
        const cgltf_mesh& sourceMesh = asset.data->meshes[meshIndex];
        for (cgltf_size primitiveIndex = 0;
             primitiveIndex < sourceMesh.primitives_count; ++primitiveIndex) {
            const cgltf_primitive& primitive = sourceMesh.primitives[primitiveIndex];
            if (primitive.type != cgltf_primitive_type_triangles) {
                error = "Only triangle-list glTF primitives are supported by the initial geometry loader";
                mesh = {};
                return false;
            }

            const cgltf_accessor* positions = nullptr;
            const cgltf_accessor* normals = nullptr;
            const cgltf_accessor* texcoords = nullptr;
            for (cgltf_size attributeIndex = 0;
                 attributeIndex < primitive.attributes_count; ++attributeIndex) {
                const cgltf_attribute& attribute = primitive.attributes[attributeIndex];
                if (attribute.type == cgltf_attribute_type_position && attribute.index == 0) {
                    positions = attribute.data;
                } else if (attribute.type == cgltf_attribute_type_normal && attribute.index == 0) {
                    normals = attribute.data;
                } else if (attribute.type == cgltf_attribute_type_texcoord && attribute.index == 0) {
                    texcoords = attribute.data;
                }
            }

            if (positions == nullptr || positions->type != cgltf_type_vec3 ||
                positions->count == 0 ||
                (normals != nullptr &&
                 (normals->type != cgltf_type_vec3 || normals->count != positions->count)) ||
                (texcoords != nullptr &&
                 (texcoords->type != cgltf_type_vec2 || texcoords->count != positions->count))) {
                error = "glTF primitive POSITION/NORMAL/TEXCOORD_0 accessors have incompatible types or counts";
                mesh = {};
                return false;
            }
            if (mesh.vertices.size() > std::numeric_limits<std::uint32_t>::max() ||
                positions->count > std::numeric_limits<std::uint32_t>::max() - mesh.vertices.size()) {
                error = "glTF primitive exceeds 32-bit vertex indexing";
                mesh = {};
                return false;
            }
            if (primitive.indices != nullptr &&
                (primitive.indices->type != cgltf_type_scalar ||
                 primitive.indices->count == 0 || primitive.indices->count % 3 != 0)) {
                error = "glTF triangle primitive index accessor must contain a non-empty multiple of three scalar indices";
                mesh = {};
                return false;
            }

            const std::uint32_t vertexBase = static_cast<std::uint32_t>(mesh.vertices.size());
            for (cgltf_size vertexIndex = 0; vertexIndex < positions->count; ++vertexIndex) {
                GltfVertex vertex{};
                if (!cgltf_accessor_read_float(positions, vertexIndex, vertex.position, 3)) {
                    error = "Unable to read glTF POSITION accessor";
                    mesh = {};
                    return false;
                }
                if (normals != nullptr &&
                    !cgltf_accessor_read_float(normals, vertexIndex, vertex.normal, 3)) {
                    error = "Unable to read glTF NORMAL accessor";
                    mesh = {};
                    return false;
                }
                if (texcoords != nullptr &&
                    !cgltf_accessor_read_float(texcoords, vertexIndex, vertex.texcoord, 2)) {
                    error = "Unable to read glTF TEXCOORD_0 accessor";
                    mesh = {};
                    return false;
                }
                if (!finiteVertex(vertex)) {
                    error = "glTF vertex attributes contain a non-finite value";
                    mesh = {};
                    return false;
                }
                mesh.vertices.push_back(vertex);
            }

            if (primitive.indices != nullptr) {
                for (cgltf_size index = 0; index < primitive.indices->count; ++index) {
                    const cgltf_size localIndex = cgltf_accessor_read_index(primitive.indices, index);
                    if (localIndex >= positions->count ||
                        localIndex > std::numeric_limits<std::uint32_t>::max() - vertexBase) {
                        error = "glTF index is outside the POSITION accessor";
                        mesh = {};
                        return false;
                    }
                    mesh.indices.push_back(vertexBase + static_cast<std::uint32_t>(localIndex));
                }
            } else {
                if (positions->count % 3 != 0) {
                    error = "Non-indexed glTF triangle primitive vertex count must be a multiple of three";
                    mesh = {};
                    return false;
                }
                for (cgltf_size index = 0; index < positions->count; ++index) {
                    mesh.indices.push_back(vertexBase + static_cast<std::uint32_t>(index));
                }
            }
        }
    }

    if (mesh.vertices.empty() || mesh.indices.empty() || mesh.indices.size() % 3 != 0) {
        error = "glTF asset contains no complete triangle geometry";
        mesh = {};
        return false;
    }
    return true;
}

} // namespace sumy
