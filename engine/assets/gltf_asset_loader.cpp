#define CGLTF_IMPLEMENTATION
#include <cgltf.h>

#include "engine/assets/gltf_asset_loader.hpp"

#include <cmath>
#include <limits>
#include <unordered_map>
#include <utility>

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

bool transformVertex(GltfVertex& vertex, const float* m) {
    const float x=vertex.position[0], y=vertex.position[1], z=vertex.position[2];
    vertex.position[0]=m[0]*x+m[4]*y+m[8]*z+m[12];
    vertex.position[1]=m[1]*x+m[5]*y+m[9]*z+m[13];
    vertex.position[2]=m[2]*x+m[6]*y+m[10]*z+m[14];
    const float a=m[0], b=m[4], c=m[8], d=m[1], e=m[5], f=m[9], g=m[2], h=m[6], i=m[10];
    const float A=e*i-f*h, B=f*g-d*i, C=d*h-e*g;
    const float det=a*A+b*B+c*C;
    if (std::abs(det)<1.0e-8F || !std::isfinite(det)) return false;
    const float nx=vertex.normal[0], ny=vertex.normal[1], nz=vertex.normal[2], q=1.0F/det;
    float tx=(A*nx+B*ny+C*nz)*q;
    float ty=((c*h-b*i)*nx+(a*i-c*g)*ny+(b*g-a*h)*nz)*q;
    float tz=((b*f-c*e)*nx+(c*d-a*f)*ny+(a*e-b*d)*nz)*q;
    const float len=std::sqrt(tx*tx+ty*ty+tz*tz);
    if (len>1.0e-8F && std::isfinite(len)) { tx/=len; ty/=len; tz/=len; }
    vertex.normal[0]=tx; vertex.normal[1]=ty; vertex.normal[2]=tz;
    return finiteVertex(vertex);
}

bool extractMesh(const cgltf_mesh& source, const cgltf_data& asset, GltfMeshData& mesh, std::string& error) {
    mesh = {};
    for (cgltf_size primitiveIndex=0; primitiveIndex<source.primitives_count; ++primitiveIndex) {
        const cgltf_primitive& primitive=source.primitives[primitiveIndex];
        if (primitive.type != cgltf_primitive_type_triangles) {
            error="Only triangle-list glTF primitives are supported by the initial geometry loader";
            return false;
        }
        const cgltf_accessor* positions=nullptr;
        const cgltf_accessor* normals=nullptr;
        const cgltf_accessor* texcoords=nullptr;
        for (cgltf_size attributeIndex=0; attributeIndex<primitive.attributes_count; ++attributeIndex) {
            const cgltf_attribute& attribute=primitive.attributes[attributeIndex];
            if (attribute.type==cgltf_attribute_type_position && attribute.index==0) positions=attribute.data;
            else if (attribute.type==cgltf_attribute_type_normal && attribute.index==0) normals=attribute.data;
            else if (attribute.type==cgltf_attribute_type_texcoord && attribute.index==0) texcoords=attribute.data;
        }
        if (positions==nullptr || positions->type!=cgltf_type_vec3 || positions->count==0 ||
            (normals && (normals->type!=cgltf_type_vec3 || normals->count!=positions->count)) ||
            (texcoords && (texcoords->type!=cgltf_type_vec2 || texcoords->count!=positions->count))) {
            error="glTF primitive POSITION/NORMAL/TEXCOORD_0 accessors have incompatible types or counts";
            return false;
        }
        if (mesh.vertices.size()>std::numeric_limits<std::uint32_t>::max() ||
            positions->count>std::numeric_limits<std::uint32_t>::max()-mesh.vertices.size()) {
            error="glTF primitive exceeds 32-bit vertex indexing";
            return false;
        }
        if (primitive.indices &&
            (primitive.indices->type!=cgltf_type_scalar || primitive.indices->count==0 ||
             primitive.indices->count%3!=0)) {
            error="glTF triangle primitive index accessor must contain a non-empty multiple of three scalar indices";
            return false;
        }
        const std::uint32_t vertexBase=static_cast<std::uint32_t>(mesh.vertices.size());
        if (mesh.indices.size() > std::numeric_limits<std::uint32_t>::max()) {
            error="glTF primitive index offset exceeds 32-bit indexing";
            return false;
        }
        const std::uint32_t firstIndex=static_cast<std::uint32_t>(mesh.indices.size());
        for (cgltf_size v=0; v<positions->count; ++v) {
            GltfVertex vertex{};
            if (!cgltf_accessor_read_float(positions,v,vertex.position,3) ||
                (normals && !cgltf_accessor_read_float(normals,v,vertex.normal,3)) ||
                (texcoords && !cgltf_accessor_read_float(texcoords,v,vertex.texcoord,2))) {
                error="Unable to read glTF vertex attribute accessor";
                return false;
            }
            if (!finiteVertex(vertex)) { error="glTF vertex attributes contain a non-finite value"; return false; }
            mesh.vertices.push_back(vertex);
        }
        if (primitive.indices) {
            for (cgltf_size k=0; k<primitive.indices->count; ++k) {
                const cgltf_size local=cgltf_accessor_read_index(primitive.indices,k);
                if (local>=positions->count ||
                    local>std::numeric_limits<std::uint32_t>::max()-vertexBase) {
                    error="glTF index is outside the POSITION accessor";
                    return false;
                }
                mesh.indices.push_back(vertexBase+static_cast<std::uint32_t>(local));
            }
        } else {
            if (positions->count%3!=0) {
                error="Non-indexed glTF triangle primitive vertex count must be a multiple of three";
                return false;
            }
            for (cgltf_size k=0; k<positions->count; ++k)
                mesh.indices.push_back(vertexBase+static_cast<std::uint32_t>(k));
        }
        const std::size_t primitiveIndexCount=mesh.indices.size()-firstIndex;
        if (primitiveIndexCount==0 || primitiveIndexCount>std::numeric_limits<std::uint32_t>::max()) {
            error="glTF primitive has an invalid index count";
            return false;
        }
        mesh.primitives.push_back({firstIndex, static_cast<std::uint32_t>(primitiveIndexCount),
                                   primitive.material ? static_cast<std::int32_t>(primitive.material - asset.materials) : -1});
    }
    if (mesh.vertices.empty() || mesh.indices.empty() || mesh.indices.size()%3!=0) {
        error="glTF mesh contains no complete triangle geometry";
        return false;
    }
    return true;
}

} // namespace

bool GltfAssetLoader::inspect(const std::filesystem::path& path,
                              GltfAssetInfo& info, std::string& error) const {
    info={}; error.clear();
    ParsedAsset asset;
    if (!parseAsset(path,asset,error)) return false;
    info.meshCount=asset.data->meshes_count;
    info.nodeCount=asset.data->nodes_count;
    info.materialCount=asset.data->materials_count;
    return true;
}

bool GltfAssetLoader::loadScene(const std::filesystem::path& path, GltfSceneData& scene,
                                std::string& error) const {
    scene={}; error.clear();
    ParsedAsset asset;
    if (!parseAsset(path,asset,error)) return false;

    scene.materials.reserve(asset.data->materials_count);
    for (cgltf_size i=0;i<asset.data->materials_count;++i) {
        const cgltf_material& source=asset.data->materials[i];
        GltfMaterial material{};
        if (source.has_pbr_metallic_roughness) {
            const cgltf_pbr_metallic_roughness& pbr=source.pbr_metallic_roughness;
            for (std::size_t channel=0;channel<4;++channel)
                material.baseColorFactor[channel]=pbr.base_color_factor[channel];
            material.metallicFactor=pbr.metallic_factor;
            material.roughnessFactor=pbr.roughness_factor;
            if (pbr.base_color_texture.texture && pbr.base_color_texture.texture->image) {
                const cgltf_image* image=pbr.base_color_texture.texture->image;
                if (image>=asset.data->images &&
                    image<asset.data->images+asset.data->images_count) {
                    material.baseColorImageIndex=static_cast<std::int32_t>(image-asset.data->images);
                }
            }
        }
        scene.materials.push_back(material);
    }

    std::unordered_map<const cgltf_mesh*,std::uint32_t> meshLookup;
    const auto addInstance = [&](const cgltf_mesh* source, const float* transform) -> bool {
        if (!source) return true;
        auto found=meshLookup.find(source);
        std::uint32_t meshIndex{};
        if (found==meshLookup.end()) {
            if (scene.meshes.size()>=std::numeric_limits<std::uint32_t>::max()) {
                error="glTF scene has too many unique meshes for 32-bit instance references";
                return false;
            }
            GltfMeshData geometry;
            if (!extractMesh(*source,*asset.data,geometry,error)) return false;
            meshIndex=static_cast<std::uint32_t>(scene.meshes.size());
            scene.meshes.push_back(std::move(geometry));
            meshLookup.emplace(source,meshIndex);
        } else meshIndex=found->second;

        GltfMeshInstance instance{};
        instance.meshIndex=meshIndex;
        if (transform) {
            for (std::size_t i=0;i<16;++i) instance.worldTransform[i]=transform[i];
        } else {
            instance.worldTransform={1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
        }
        scene.instances.push_back(instance);
        return true;
    };

    const auto collectNode = [&](const cgltf_node* root, auto&& self) -> bool {
        if (root->mesh) {
            std::array<cgltf_float,16> world{};
            cgltf_node_transform_world(root,world.data());
            if (!addInstance(root->mesh,world.data())) return false;
        }
        for (cgltf_size child=0;child<root->children_count;++child)
            if (!self(root->children[child],self)) return false;
        return true;
    };

    if (asset.data->scenes_count>0) {
        const cgltf_scene* selected=asset.data->scene ? asset.data->scene : &asset.data->scenes[0];
        for (cgltf_size root=0;root<selected->nodes_count;++root)
            if (!collectNode(selected->nodes[root],collectNode)) { scene={}; return false; }
    } else if (asset.data->nodes_count>0) {
        for (cgltf_size n=0;n<asset.data->nodes_count;++n)
            if (asset.data->nodes[n].parent==nullptr &&
                !collectNode(&asset.data->nodes[n],collectNode)) { scene={}; return false; }
    } else {
        for (cgltf_size n=0;n<asset.data->meshes_count;++n)
            if (!addInstance(&asset.data->meshes[n],nullptr)) { scene={}; return false; }
    }

    if (scene.meshes.empty() || scene.instances.empty()) {
        error="glTF scene contains no complete triangle mesh instances";
        scene={};
        return false;
    }
    return true;
}

bool GltfAssetLoader::loadGeometry(const std::filesystem::path& path,
                                   GltfMeshData& mesh, std::string& error) const {
    mesh={};
    GltfSceneData scene;
    if (!loadScene(path,scene,error)) return false;
    for (const GltfMeshInstance& instance:scene.instances) {
        if (instance.meshIndex>=scene.meshes.size()) {
            error="glTF scene instance references a missing mesh";
            mesh={};
            return false;
        }
        const GltfMeshData& source=scene.meshes[instance.meshIndex];
        if (mesh.vertices.size()>std::numeric_limits<std::uint32_t>::max() ||
            source.vertices.size()>std::numeric_limits<std::uint32_t>::max()-mesh.vertices.size()) {
            error="Flattened glTF scene exceeds 32-bit vertex indexing";
            mesh={};
            return false;
        }
        const std::uint32_t base=static_cast<std::uint32_t>(mesh.vertices.size());
        for (GltfVertex vertex:source.vertices) {
            if (!transformVertex(vertex,instance.worldTransform.data())) {
                error="glTF node transform is singular or produced invalid vertex data";
                mesh={};
                return false;
            }
            mesh.vertices.push_back(vertex);
        }
        for (const std::uint32_t index:source.indices) {
            if (index>=source.vertices.size() ||
                index>std::numeric_limits<std::uint32_t>::max()-base) {
                error="glTF mesh index is outside the source vertex array";
                mesh={};
                return false;
            }
            mesh.indices.push_back(base+index);
        }
    }
    return true;
}

} // namespace sumy
