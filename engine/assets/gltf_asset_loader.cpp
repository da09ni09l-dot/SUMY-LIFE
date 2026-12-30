#define CGLTF_IMPLEMENTATION
#include <cgltf.h>

#include "engine/assets/gltf_asset_loader.hpp"

#include <cmath>
#include <cctype>
#include <fstream>
#include <iterator>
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

int base64Value(const unsigned char value) {
    if (value >= 'A' && value <= 'Z') return value - 'A';
    if (value >= 'a' && value <= 'z') return value - 'a' + 26;
    if (value >= '0' && value <= '9') return value - '0' + 52;
    if (value == '+') return 62;
    if (value == '/') return 63;
    return -1;
}

bool decodeDataUri(const std::string& uri, GltfImageData& image, std::string& error) {
    const std::size_t comma = uri.find(',');
    if (comma == std::string::npos || uri.rfind("data:", 0) != 0) {
        error = "glTF image data URI is malformed";
        return false;
    }
    const std::string metadata = uri.substr(5, comma - 5);
    image.mimeType = metadata.substr(0, metadata.find(';'));
    if (metadata.find(";base64") == std::string::npos) {
        error = "Non-base64 glTF image data URIs are not supported yet";
        return false;
    }

    // Strip permitted ASCII whitespace, then validate the complete base64
    // structure before emitting bytes. Padding is only legal in the final
    // quartet and must be canonical.
    std::string payload;
    payload.reserve(uri.size() - comma - 1);
    for (const unsigned char ch : uri.substr(comma + 1)) {
        if (ch == '\\r' || ch == '\\n' || ch == ' ' || ch == '\\t') continue;
        payload.push_back(static_cast<char>(ch));
    }
    if (payload.empty() || payload.size() % 4 != 0) {
        error = "glTF image data URI has an invalid base64 length";
        return false;
    }

    image.encodedBytes.clear();
    image.encodedBytes.reserve((payload.size() / 4) * 3);
    for (std::size_t offset = 0; offset < payload.size(); offset += 4) {
        const bool finalQuartet = offset + 4 == payload.size();
        const char c0 = payload[offset];
        const char c1 = payload[offset + 1];
        const char c2 = payload[offset + 2];
        const char c3 = payload[offset + 3];
        const int v0 = base64Value(static_cast<unsigned char>(c0));
        const int v1 = base64Value(static_cast<unsigned char>(c1));
        const int v2 = c2 == '=' ? 0 : base64Value(static_cast<unsigned char>(c2));
        const int v3 = c3 == '=' ? 0 : base64Value(static_cast<unsigned char>(c3));
        const bool pad2 = c2 == '=';
        const bool pad1 = c3 == '=';
        if (v0 < 0 || v1 < 0 || v2 < 0 || v3 < 0 ||
            (pad2 && (!pad1 || !finalQuartet)) ||
            (pad1 && !finalQuartet) ||
            (pad2 && (v1 & 0x0f) != 0) ||
            (!pad2 && pad1 && (v2 & 0x03) != 0)) {
            error = "glTF image data URI contains invalid base64 or padding";
            image.encodedBytes.clear();
            return false;
        }
        image.encodedBytes.push_back(static_cast<std::uint8_t>((v0 << 2) | (v1 >> 4)));
        if (!pad2)
            image.encodedBytes.push_back(static_cast<std::uint8_t>(((v1 & 0x0f) << 4) | (v2 >> 2)));
        if (!pad1)
            image.encodedBytes.push_back(static_cast<std::uint8_t>(((v2 & 0x03) << 6) | v3));
    }
    if (image.encodedBytes.empty()) {
        error = "glTF image data URI contains no image bytes";
        return false;
    }
    return true;
}

std::string inferImageMimeType(const std::filesystem::path& path) {
    std::string extension = path.extension().string();
    for (char& ch : extension) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    if (extension == ".png") return "image/png";
    if (extension == ".jpg" || extension == ".jpeg") return "image/jpeg";
    if (extension == ".webp") return "image/webp";
    if (extension == ".ktx2") return "image/ktx2";
    return {};
}

bool loadImage(const cgltf_image& source, const std::filesystem::path& assetPath,
               const cgltf_data& asset, GltfImageData& image, std::string& error) {
    image = {};
    if (source.uri != nullptr) {
        image.sourceUri = source.uri;
        if (image.sourceUri.rfind("data:", 0) == 0)
            return decodeDataUri(image.sourceUri, image, error);
        const std::filesystem::path imagePath = assetPath.parent_path() / std::filesystem::path(image.sourceUri);
        std::ifstream input(imagePath, std::ios::binary);
        if (!input) {
            error = "Unable to open external glTF image: " + imagePath.string();
            return false;
        }
        image.encodedBytes.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
        image.mimeType = inferImageMimeType(imagePath);
        if (image.encodedBytes.empty()) {
            error = "External glTF image is empty: " + imagePath.string();
            return false;
        }
    } else if (source.buffer_view != nullptr) {
        const cgltf_buffer_view& view = *source.buffer_view;
        if (view.buffer == nullptr || view.buffer->data == nullptr ||
            view.offset > view.buffer->size || view.size > view.buffer->size - view.offset) {
            error = "glTF image bufferView references unavailable or out-of-range buffer data";
            return false;
        }
        const auto* begin = static_cast<const std::uint8_t*>(view.buffer->data) + view.offset;
        image.encodedBytes.assign(begin, begin + view.size);
    } else {
        error = "glTF image has neither a URI nor a bufferView";
        return false;
    }
    if (source.mime_type != nullptr) image.mimeType = source.mime_type;
    if (image.encodedBytes.empty()) {
        error = "glTF image has no encoded bytes";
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

    scene.images.reserve(asset.data->images_count);
    for (cgltf_size i = 0; i < asset.data->images_count; ++i) {
        GltfImageData image;
        if (!loadImage(asset.data->images[i], path, *asset.data, image, error)) {
            scene = {};
            return false;
        }
        scene.images.push_back(std::move(image));
    }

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
                for (cgltf_size imageIndex = 0; imageIndex < asset.data->images_count; ++imageIndex) {
                    if (image == &asset.data->images[imageIndex]) {
                        material.baseColorImageIndex = static_cast<std::int32_t>(imageIndex);
                        break;
                    }
                }
            }
        }
        if (source.normal_texture.texture && source.normal_texture.texture->image) {
            const cgltf_image* image=source.normal_texture.texture->image;
            material.normalTextureScale=source.normal_texture.scale;
            if (!std::isfinite(material.normalTextureScale)) {
                error="glTF normal texture scale is not finite";
                scene={};
                return false;
            }
            for (cgltf_size imageIndex = 0; imageIndex < asset.data->images_count; ++imageIndex) {
                if (image == &asset.data->images[imageIndex]) {
                    material.normalImageIndex = static_cast<std::int32_t>(imageIndex);
                    break;
                }
            }
            if (material.normalImageIndex < 0) {
                error="glTF normal texture references an image outside the asset image array";
                scene={};
                return false;
            }
            GltfImageData& normalImage=scene.images[static_cast<std::size_t>(material.normalImageIndex)];
            normalImage.linearData=true;
        }
        scene.materials.push_back(material);
    }
    for (const GltfMaterial& material : scene.materials) {
        if (material.baseColorImageIndex >= 0 &&
            scene.images[static_cast<std::size_t>(material.baseColorImageIndex)].linearData) {
            error="A glTF image cannot currently be shared by base-color and normal-map slots";
            scene={};
            return false;
        }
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
