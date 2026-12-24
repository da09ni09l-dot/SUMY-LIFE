#define CGLTF_IMPLEMENTATION
#include <cgltf.h>

#include "engine/assets/gltf_asset_loader.hpp"

#include <array>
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

bool transformVertex(GltfVertex& vertex, const cgltf_float* m) {
    const float x=vertex.position[0], y=vertex.position[1], z=vertex.position[2];
    vertex.position[0]=m[0]*x+m[4]*y+m[8]*z+m[12];
    vertex.position[1]=m[1]*x+m[5]*y+m[9]*z+m[13];
    vertex.position[2]=m[2]*x+m[6]*y+m[10]*z+m[14];
    const float a=m[0], b=m[4], c=m[8], d=m[1], e=m[5], f=m[9], g=m[2], h=m[6], i=m[10];
    const float A=e*i-f*h, B=f*g-d*i, C=d*h-e*g;
    const float det=a*A+b*B+c*C;
    if (std::abs(det)<1.0e-8F || !std::isfinite(det)) return false;
    const float nx=vertex.normal[0], ny=vertex.normal[1], nz=vertex.normal[2], q=1.0F/det;
    float tx=(A*nx+(c*h-b*i)*ny+(b*f-c*e)*nz)*q;
    float ty=(B*nx+(a*i-c*g)*ny+(c*d-a*f)*nz)*q;
    float tz=(C*nx+(b*g-a*h)*ny+(a*e-b*d)*nz)*q;
    const float len=std::sqrt(tx*tx+ty*ty+tz*tz);
    if (len>1.0e-8F && std::isfinite(len)) { tx/=len; ty/=len; tz/=len; }
    vertex.normal[0]=tx; vertex.normal[1]=ty; vertex.normal[2]=tz;
    return finiteVertex(vertex);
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

    struct MeshInstance { const cgltf_mesh* mesh; std::array<cgltf_float, 16> transform; };
    std::vector<MeshInstance> instances;
    const auto collectNode = [&](const cgltf_node* root, auto&& self) -> void {
        if (root->mesh != nullptr) {
            MeshInstance instance{};
            instance.mesh = root->mesh;
            cgltf_node_transform_world(root, instance.transform.data());
            instances.push_back(instance);
        }
        for (cgltf_size child=0; child<root->children_count; ++child) self(root->children[child], self);
    };
    if (asset.data->scenes_count > 0) {
        const cgltf_scene* scene = asset.data->scene != nullptr ? asset.data->scene : &asset.data->scenes[0];
        for (cgltf_size root=0; root<scene->nodes_count; ++root) collectNode(scene->nodes[root], collectNode);
    } else if (asset.data->nodes_count > 0) {
        for (cgltf_size n=0; n<asset.data->nodes_count; ++n)
            if (asset.data->nodes[n].parent == nullptr) collectNode(&asset.data->nodes[n], collectNode);
    } else {
        for (cgltf_size n=0; n<asset.data->meshes_count; ++n)
            instances.push_back({&asset.data->meshes[n], {}});
    }
    for (const MeshInstance& instance : instances) {
        const cgltf_mesh& sourceMesh = *instance.mesh;
        const cgltf_float* worldTransform = asset.data->nodes_count > 0 ? instance.transform.data() : nullptr;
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
                if (worldTransform != nullptr && !transformVertex(vertex, worldTransform)) {
                    error = "glTF node transform is singular or produced invalid vertex data";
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
