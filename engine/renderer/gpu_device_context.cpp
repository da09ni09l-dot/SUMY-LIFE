#include "engine/renderer/gpu_device_context.hpp"

#include "engine/assets/image_decoder.hpp"

#include <SDL3/SDL_filesystem.h>

#include <cmath>
#include <cstring>
#include <limits>
#include <string>
#include <utility>

namespace sumy {

GpuDeviceContext::~GpuDeviceContext() {
    shutdown();
}

bool GpuDeviceContext::initialize(SDL_Window* window, const bool debugMode,
                                  const char* preferredDriver) {
    if (device_ != nullptr) {
        lastError_ = "GPU device context is already initialized";
        return false;
    }
    if (window == nullptr) {
        lastError_ = "Cannot initialize GPU device without a valid SDL window";
        return false;
    }

    constexpr SDL_GPUShaderFormat shaderFormats =
        SDL_GPU_SHADERFORMAT_SPIRV |
        SDL_GPU_SHADERFORMAT_DXIL |
        SDL_GPU_SHADERFORMAT_DXBC;

    device_ = SDL_CreateGPUDevice(shaderFormats, debugMode, preferredDriver);
    if (device_ == nullptr) {
        lastError_ = SDL_GetError();
        return false;
    }

    if (!SDL_ClaimWindowForGPUDevice(device_, window)) {
        lastError_ = SDL_GetError();
        SDL_DestroyGPUDevice(device_);
        device_ = nullptr;
        return false;
    }

    window_ = window;

    SDL_GPUTextureFormat fallbackFormat = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    if (!SDL_GPUTextureSupportsFormat(device_, fallbackFormat, SDL_GPU_TEXTURETYPE_2D,
                                      SDL_GPU_TEXTUREUSAGE_SAMPLER)) {
        lastError_ = "GPU does not support the fallback RGBA8 sample texture";
        shutdown();
        return false;
    }
    const SDL_GPUTextureCreateInfo fallbackInfo{
        SDL_GPU_TEXTURETYPE_2D, fallbackFormat, SDL_GPU_TEXTUREUSAGE_SAMPLER,
        1, 1, 1, 1, SDL_GPU_SAMPLECOUNT_1, 0
    };
    fallbackWhiteTexture_ = SDL_CreateGPUTexture(device_, &fallbackInfo);
    if (fallbackWhiteTexture_ == nullptr) {
        lastError_ = SDL_GetError();
        shutdown();
        return false;
    }
    const SDL_GPUTransferBufferCreateInfo fallbackTransferInfo{
        SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, 4, 0
    };
    SDL_GPUTransferBuffer* fallbackTransfer =
        SDL_CreateGPUTransferBuffer(device_, &fallbackTransferInfo);
    if (fallbackTransfer == nullptr) {
        lastError_ = SDL_GetError();
        shutdown();
        return false;
    }
    void* fallbackPixels = SDL_MapGPUTransferBuffer(device_, fallbackTransfer, false);
    if (fallbackPixels == nullptr) {
        lastError_ = SDL_GetError();
        SDL_ReleaseGPUTransferBuffer(device_, fallbackTransfer);
        shutdown();
        return false;
    }
    const Uint8 whitePixel[4] = {255, 255, 255, 255};
    std::memcpy(fallbackPixels, whitePixel, sizeof(whitePixel));
    SDL_UnmapGPUTransferBuffer(device_, fallbackTransfer);
    SDL_GPUCommandBuffer* fallbackCommand = SDL_AcquireGPUCommandBuffer(device_);
    if (fallbackCommand == nullptr) {
        lastError_ = SDL_GetError();
        SDL_ReleaseGPUTransferBuffer(device_, fallbackTransfer);
        shutdown();
        return false;
    }
    SDL_GPUCopyPass* fallbackCopy = SDL_BeginGPUCopyPass(fallbackCommand);
    if (fallbackCopy == nullptr) {
        lastError_ = SDL_GetError();
        SDL_CancelGPUCommandBuffer(fallbackCommand);
        SDL_ReleaseGPUTransferBuffer(device_, fallbackTransfer);
        shutdown();
        return false;
    }
    const SDL_GPUTextureTransferInfo fallbackSource{fallbackTransfer, 0, 1, 1};
    const SDL_GPUTextureRegion fallbackDestination{
        fallbackWhiteTexture_, 0, 0, 0, 0, 0, 1, 1, 1
    };
    SDL_UploadToGPUTexture(fallbackCopy, &fallbackSource, &fallbackDestination, false);
    SDL_EndGPUCopyPass(fallbackCopy);
    if (!SDL_SubmitGPUCommandBuffer(fallbackCommand) || !SDL_WaitForGPUIdle(device_)) {
        lastError_ = SDL_GetError();
        SDL_ReleaseGPUTransferBuffer(device_, fallbackTransfer);
        shutdown();
        return false;
    }
    SDL_ReleaseGPUTransferBuffer(device_, fallbackTransfer);

    const SDL_GPUSamplerCreateInfo fallbackSamplerInfo{
        SDL_GPU_FILTER_LINEAR, SDL_GPU_FILTER_LINEAR,
        SDL_GPU_SAMPLERMIPMAPMODE_NEAREST,
        SDL_GPU_SAMPLERADDRESSMODE_REPEAT, SDL_GPU_SAMPLERADDRESSMODE_REPEAT,
        SDL_GPU_SAMPLERADDRESSMODE_REPEAT,
        0.0F, 1.0F, SDL_GPU_COMPAREOP_NEVER, 0.0F, 0.0F,
        false, false, 0, 0, 0
    };
    fallbackSampler_ = SDL_CreateGPUSampler(device_, &fallbackSamplerInfo);
    if (fallbackSampler_ == nullptr) {
        lastError_ = SDL_GetError();
        shutdown();
        return false;
    }

    lastError_.clear();
    return true;
}

void GpuDeviceContext::shutdown() noexcept {
    if (device_ == nullptr) {
        window_ = nullptr;
        depthTexture_ = nullptr;
        depthWidth_ = 0;
        depthHeight_ = 0;
        return;
    }

    // Ensure no submitted work still references resources before releasing
    // the window's swapchain and destroying the device.
    SDL_WaitForGPUIdle(device_);
    if (trianglePipeline_ != nullptr) {
        SDL_ReleaseGPUGraphicsPipeline(device_, trianglePipeline_);
        trianglePipeline_ = nullptr;
    }
    if (meshPipeline_ != nullptr) {
        SDL_ReleaseGPUGraphicsPipeline(device_, meshPipeline_);
        meshPipeline_ = nullptr;
    }
    if (meshVertexBuffer_ != nullptr) {
        SDL_ReleaseGPUBuffer(device_, meshVertexBuffer_);
        meshVertexBuffer_ = nullptr;
    }
    if (meshIndexBuffer_ != nullptr) {
        SDL_ReleaseGPUBuffer(device_, meshIndexBuffer_);
        meshIndexBuffer_ = nullptr;
    }
    meshIndexCount_ = 0;
    releaseSceneTextures();
    if (fallbackWhiteTexture_ != nullptr) {
        SDL_ReleaseGPUTexture(device_, fallbackWhiteTexture_);
        fallbackWhiteTexture_ = nullptr;
    }
    if (fallbackSampler_ != nullptr) {
        SDL_ReleaseGPUSampler(device_, fallbackSampler_);
        fallbackSampler_ = nullptr;
    }
    pipelineColorFormat_ = SDL_GPU_TEXTUREFORMAT_INVALID;
    meshPipelineColorFormat_ = SDL_GPU_TEXTUREFORMAT_INVALID;
    if (depthTexture_ != nullptr) {
        SDL_ReleaseGPUTexture(device_, depthTexture_);
        depthTexture_ = nullptr;
        depthWidth_ = 0;
        depthHeight_ = 0;
    }
    if (window_ != nullptr) {
        SDL_ReleaseWindowFromGPUDevice(device_, window_);
    }
    SDL_DestroyGPUDevice(device_);
    device_ = nullptr;
    window_ = nullptr;
}


bool GpuDeviceContext::renderClearFrame(const float red, const float green, const float blue) {
    return renderFrame(red, green, blue, false, false);
}

bool GpuDeviceContext::renderTriangleFrame(const float red, const float green, const float blue) {
    return renderFrame(red, green, blue, true, false);
}

bool GpuDeviceContext::renderMeshFrame(const float red, const float green, const float blue,
                                       const float aspectRatio) {
    return renderFrame(red, green, blue, false, true, aspectRatio);
}

bool GpuDeviceContext::uploadMesh(const GltfMeshData& mesh) {
    if (!isInitialized()) {
        lastError_ = "GPU device context is not initialized";
        return false;
    }
    if (mesh.vertices.empty() || mesh.indices.empty() || mesh.indices.size() % 3 != 0 ||
        mesh.vertices.size() > std::numeric_limits<Uint32>::max() / sizeof(GltfVertex) ||
        mesh.indices.size() > std::numeric_limits<Uint32>::max() / sizeof(std::uint32_t)) {
        lastError_ = "GPU mesh is empty, incomplete, or too large";
        return false;
    }
    for (const std::uint32_t index : mesh.indices) {
        if (index >= mesh.vertices.size()) {
            lastError_ = "GPU mesh index is outside the vertex array";
            return false;
        }
    }
    if (!SDL_WaitForGPUIdle(device_)) {
        lastError_ = SDL_GetError();
        return false;
    }

    const Uint32 vertexBytes = static_cast<Uint32>(mesh.vertices.size() * sizeof(GltfVertex));
    const Uint32 indexBytes = static_cast<Uint32>(mesh.indices.size() * sizeof(std::uint32_t));
    SDL_GPUBufferCreateInfo vbInfo{};
    vbInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
    vbInfo.size = vertexBytes;
    SDL_GPUBufferCreateInfo ibInfo{};
    ibInfo.usage = SDL_GPU_BUFFERUSAGE_INDEX;
    ibInfo.size = indexBytes;
    SDL_GPUBuffer* vb = SDL_CreateGPUBuffer(device_, &vbInfo);
    SDL_GPUBuffer* ib = SDL_CreateGPUBuffer(device_, &ibInfo);

    SDL_GPUTransferBufferCreateInfo vtInfo{};
    vtInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    vtInfo.size = vertexBytes;
    SDL_GPUTransferBufferCreateInfo itInfo{};
    itInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    itInfo.size = indexBytes;
    SDL_GPUTransferBuffer* vt = SDL_CreateGPUTransferBuffer(device_, &vtInfo);
    SDL_GPUTransferBuffer* it = SDL_CreateGPUTransferBuffer(device_, &itInfo);
    const auto cleanup = [&]() {
        if (vb) SDL_ReleaseGPUBuffer(device_, vb);
        if (ib) SDL_ReleaseGPUBuffer(device_, ib);
        if (vt) SDL_ReleaseGPUTransferBuffer(device_, vt);
        if (it) SDL_ReleaseGPUTransferBuffer(device_, it);
    };
    if (!vb || !ib || !vt || !it) {
        lastError_ = SDL_GetError();
        cleanup();
        return false;
    }

    void* vm = SDL_MapGPUTransferBuffer(device_, vt, false);
    void* im = SDL_MapGPUTransferBuffer(device_, it, false);
    if (!vm || !im) {
        lastError_ = SDL_GetError();
        if (vm) SDL_UnmapGPUTransferBuffer(device_, vt);
        if (im) SDL_UnmapGPUTransferBuffer(device_, it);
        cleanup();
        return false;
    }
    std::memcpy(vm, mesh.vertices.data(), vertexBytes);
    std::memcpy(im, mesh.indices.data(), indexBytes);
    SDL_UnmapGPUTransferBuffer(device_, vt);
    SDL_UnmapGPUTransferBuffer(device_, it);

    SDL_GPUCommandBuffer* command = SDL_AcquireGPUCommandBuffer(device_);
    if (!command) {
        lastError_ = SDL_GetError();
        cleanup();
        return false;
    }
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(command);
    if (!copy) {
        lastError_ = SDL_GetError();
        SDL_CancelGPUCommandBuffer(command);
        cleanup();
        return false;
    }
    const SDL_GPUTransferBufferLocation vsrc{vt, 0};
    const SDL_GPUBufferRegion vdst{vb, 0, vertexBytes};
    const SDL_GPUTransferBufferLocation isrc{it, 0};
    const SDL_GPUBufferRegion idst{ib, 0, indexBytes};
    SDL_UploadToGPUBuffer(copy, &vsrc, &vdst, false);
    SDL_UploadToGPUBuffer(copy, &isrc, &idst, false);
    SDL_EndGPUCopyPass(copy);
    if (!SDL_SubmitGPUCommandBuffer(command) || !SDL_WaitForGPUIdle(device_)) {
        lastError_ = SDL_GetError();
        cleanup();
        return false;
    }
    SDL_ReleaseGPUTransferBuffer(device_, vt);
    SDL_ReleaseGPUTransferBuffer(device_, it);
    if (meshVertexBuffer_) SDL_ReleaseGPUBuffer(device_, meshVertexBuffer_);
    if (meshIndexBuffer_) SDL_ReleaseGPUBuffer(device_, meshIndexBuffer_);
    meshVertexBuffer_ = vb;
    meshIndexBuffer_ = ib;
    meshIndexCount_ = static_cast<Uint32>(mesh.indices.size());
    sceneMeshRanges_.clear();
    scenePrimitiveRanges_.clear();
    sceneMaterials_.clear();
    sceneInstances_.clear();
    lastError_.clear();
    return true;
}

void GpuDeviceContext::releaseSceneTextures() noexcept {
    if (device_ == nullptr) {
        sceneTextures_.clear();
        sceneSampler_ = nullptr;
        return;
    }
    for (SDL_GPUTexture* texture : sceneTextures_) {
        if (texture != nullptr) SDL_ReleaseGPUTexture(device_, texture);
    }
    sceneTextures_.clear();
    if (sceneSampler_ != nullptr) {
        SDL_ReleaseGPUSampler(device_, sceneSampler_);
        sceneSampler_ = nullptr;
    }
}

bool GpuDeviceContext::uploadScene(const GltfSceneData& scene) {
    if (scene.meshes.empty() || scene.instances.empty()) {
        lastError_ = "GPU scene must contain mesh geometry and at least one instance";
        return false;
    }

    std::vector<bool> imageUsedAsBaseColor(scene.images.size(), false);
    std::vector<bool> imageUsedAsNormal(scene.images.size(), false);
    for (const GltfMaterial& material : scene.materials) {
        for (const float component : material.baseColorFactor) {
            if (!std::isfinite(component)) {
                lastError_ = "GPU scene material contains a non-finite base-color factor";
                return false;
            }
        }
        if (!std::isfinite(material.normalTextureScale)) {
            lastError_ = "GPU scene material contains a non-finite normal texture scale";
            return false;
        }
        if (material.baseColorImageIndex < -1 ||
            (material.baseColorImageIndex >= 0 &&
             static_cast<size_t>(material.baseColorImageIndex) >= scene.images.size())) {
            lastError_ = "GPU scene material references a missing base-color image";
            return false;
        }
        if (material.normalImageIndex < -1 ||
            (material.normalImageIndex >= 0 &&
             static_cast<size_t>(material.normalImageIndex) >= scene.images.size())) {
            lastError_ = "GPU scene material references a missing normal-map image";
            return false;
        }
        if (material.baseColorImageIndex >= 0)
            imageUsedAsBaseColor[static_cast<size_t>(material.baseColorImageIndex)] = true;
        if (material.normalImageIndex >= 0)
            imageUsedAsNormal[static_cast<size_t>(material.normalImageIndex)] = true;
    }
    for (size_t imageIndex = 0; imageIndex < scene.images.size(); ++imageIndex) {
        if (imageUsedAsBaseColor[imageIndex] && imageUsedAsNormal[imageIndex]) {
            lastError_ = "GPU scene cannot use one glTF image as both sRGB base color and linear normal map";
            return false;
        }
        if (imageUsedAsNormal[imageIndex] && !scene.images[imageIndex].linearData) {
            lastError_ = "GPU scene normal-map image is not marked as linear data";
            return false;
        }
    }

    GltfMeshData combined;
    std::vector<MeshRange> ranges;
    std::vector<PrimitiveRange> primitiveRanges;
    ranges.reserve(scene.meshes.size());
    for (const GltfMeshData& mesh : scene.meshes) {
        if (mesh.vertices.empty() || mesh.indices.empty() || mesh.indices.size() % 3 != 0 ||
            combined.vertices.size() > static_cast<size_t>(std::numeric_limits<Sint32>::max()) ||
            combined.indices.size() > std::numeric_limits<Uint32>::max() ||
            mesh.vertices.size() > static_cast<size_t>(std::numeric_limits<Sint32>::max()) - combined.vertices.size() ||
            mesh.indices.size() > std::numeric_limits<Uint32>::max() - combined.indices.size()) {
            lastError_ = "GPU scene contains empty, incomplete, or oversized mesh geometry";
            return false;
        }
        const Uint32 meshFirstIndex = static_cast<Uint32>(combined.indices.size());
        const Sint32 vertexOffset = static_cast<Sint32>(combined.vertices.size());
        for (const std::uint32_t index : mesh.indices) {
            if (index >= mesh.vertices.size()) {
                lastError_ = "GPU scene mesh index is outside its vertex array";
                return false;
            }
            combined.indices.push_back(index);
        }
        combined.vertices.insert(combined.vertices.end(), mesh.vertices.begin(), mesh.vertices.end());

        const Uint32 firstPrimitive = static_cast<Uint32>(primitiveRanges.size());
        if (mesh.primitives.empty()) {
            primitiveRanges.push_back({meshFirstIndex, static_cast<Uint32>(mesh.indices.size()),
                                       vertexOffset, -1});
        } else {
            for (const GltfPrimitiveRange& primitive : mesh.primitives) {
                if (primitive.indexCount == 0 || primitive.indexCount % 3 != 0 ||
                    primitive.firstIndex > mesh.indices.size() ||
                    primitive.indexCount > mesh.indices.size() - primitive.firstIndex) {
                    lastError_ = "GPU scene contains an invalid glTF primitive index range";
                    return false;
                }
                if (primitive.materialIndex < -1 ||
                    (primitive.materialIndex >= 0 &&
                     static_cast<size_t>(primitive.materialIndex) >= scene.materials.size())) {
                    lastError_ = "GPU scene primitive references a missing material";
                    return false;
                }
                primitiveRanges.push_back({meshFirstIndex + primitive.firstIndex,
                                           primitive.indexCount, vertexOffset,
                                           primitive.materialIndex});
            }
        }
        ranges.push_back({firstPrimitive,
                          static_cast<Uint32>(primitiveRanges.size()) - firstPrimitive});
    }

    for (const GltfMeshInstance& instance : scene.instances) {
        if (instance.meshIndex >= ranges.size()) {
            lastError_ = "GPU scene instance references a missing mesh";
            return false;
        }
        for (const float component : instance.worldTransform) {
            if (!std::isfinite(component)) {
                lastError_ = "GPU scene instance transform contains a non-finite value";
                return false;
            }
        }
    }
    if (!uploadMesh(combined)) return false;

    // Decode and upload each glTF image once; primitive draws bind the matching
    // base-color image through the scene material's image index.
    std::vector<SDL_GPUTexture*> uploadedTextures;
    uploadedTextures.reserve(scene.images.size());
    SDL_GPUSampler* uploadedSampler = nullptr;
    const auto cleanupUploads = [&]() {
        for (SDL_GPUTexture* texture : uploadedTextures) {
            if (texture != nullptr) SDL_ReleaseGPUTexture(device_, texture);
        }
        if (uploadedSampler != nullptr) SDL_ReleaseGPUSampler(device_, uploadedSampler);
    };

    for (const GltfImageData& sourceImage : scene.images) {
        DecodedImage decoded;
        std::string decodeError;
        if (!decodeImageRgba8(sourceImage.encodedBytes, decoded, decodeError)) {
            lastError_ = "Could not decode glTF image: " + decodeError;
            cleanupUploads();
            sceneInstances_.clear();
            sceneMeshRanges_.clear();
            return false;
        }
        if (decoded.width == 0 || decoded.height == 0 ||
            decoded.rgba.empty() ||
            decoded.rgba.size() > std::numeric_limits<Uint32>::max()) {
            lastError_ = "Decoded glTF image has invalid dimensions or exceeds GPU upload limits";
            cleanupUploads();
            sceneInstances_.clear();
            sceneMeshRanges_.clear();
            return false;
        }

        SDL_GPUTextureFormat textureFormat = sourceImage.linearData
            ? SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM
            : SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB;
        if (!SDL_GPUTextureSupportsFormat(device_, textureFormat, SDL_GPU_TEXTURETYPE_2D,
                                          SDL_GPU_TEXTUREUSAGE_SAMPLER)) {
            if (sourceImage.linearData) {
                lastError_ = "GPU does not support linear RGBA8 textures required for normal maps";
                cleanupUploads();
                sceneInstances_.clear();
                sceneMeshRanges_.clear();
                return false;
            }
            textureFormat = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
            if (!SDL_GPUTextureSupportsFormat(device_, textureFormat, SDL_GPU_TEXTURETYPE_2D,
                                              SDL_GPU_TEXTUREUSAGE_SAMPLER)) {
                lastError_ = "GPU does not support a sampleable RGBA8 texture format";
                cleanupUploads();
                sceneInstances_.clear();
                sceneMeshRanges_.clear();
                return false;
            }
        }

        const SDL_GPUTextureCreateInfo textureInfo{
            SDL_GPU_TEXTURETYPE_2D, textureFormat, SDL_GPU_TEXTUREUSAGE_SAMPLER,
            decoded.width, decoded.height, 1, 1, SDL_GPU_SAMPLECOUNT_1, 0
        };
        SDL_GPUTexture* texture = SDL_CreateGPUTexture(device_, &textureInfo);
        if (texture == nullptr) {
            lastError_ = SDL_GetError();
            cleanupUploads();
            sceneInstances_.clear();
            sceneMeshRanges_.clear();
            return false;
        }

        const Uint32 byteCount = static_cast<Uint32>(decoded.rgba.size());
        const SDL_GPUTransferBufferCreateInfo transferInfo{
            SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, byteCount, 0
        };
        SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(device_, &transferInfo);
        if (transfer == nullptr) {
            lastError_ = SDL_GetError();
            SDL_ReleaseGPUTexture(device_, texture);
            cleanupUploads();
            sceneInstances_.clear();
            sceneMeshRanges_.clear();
            return false;
        }

        void* mapped = SDL_MapGPUTransferBuffer(device_, transfer, false);
        if (mapped == nullptr) {
            lastError_ = SDL_GetError();
            SDL_ReleaseGPUTransferBuffer(device_, transfer);
            SDL_ReleaseGPUTexture(device_, texture);
            cleanupUploads();
            sceneInstances_.clear();
            sceneMeshRanges_.clear();
            return false;
        }
        std::memcpy(mapped, decoded.rgba.data(), decoded.rgba.size());
        SDL_UnmapGPUTransferBuffer(device_, transfer);

        SDL_GPUCommandBuffer* command = SDL_AcquireGPUCommandBuffer(device_);
        if (command == nullptr) {
            lastError_ = SDL_GetError();
            SDL_ReleaseGPUTransferBuffer(device_, transfer);
            SDL_ReleaseGPUTexture(device_, texture);
            cleanupUploads();
            sceneInstances_.clear();
            sceneMeshRanges_.clear();
            return false;
        }
        SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(command);
        if (copy == nullptr) {
            lastError_ = SDL_GetError();
            SDL_CancelGPUCommandBuffer(command);
            SDL_ReleaseGPUTransferBuffer(device_, transfer);
            SDL_ReleaseGPUTexture(device_, texture);
            cleanupUploads();
            sceneInstances_.clear();
            sceneMeshRanges_.clear();
            return false;
        }
        const SDL_GPUTextureTransferInfo source{transfer, 0, decoded.width, decoded.height};
        const SDL_GPUTextureRegion destination{
            texture, 0, 0, 0, 0, 0, decoded.width, decoded.height, 1
        };
        SDL_UploadToGPUTexture(copy, &source, &destination, false);
        SDL_EndGPUCopyPass(copy);
        if (!SDL_SubmitGPUCommandBuffer(command) || !SDL_WaitForGPUIdle(device_)) {
            lastError_ = SDL_GetError();
            SDL_ReleaseGPUTransferBuffer(device_, transfer);
            SDL_ReleaseGPUTexture(device_, texture);
            cleanupUploads();
            sceneInstances_.clear();
            sceneMeshRanges_.clear();
            return false;
        }
        SDL_ReleaseGPUTransferBuffer(device_, transfer);
        uploadedTextures.push_back(texture);
    }

    if (!scene.images.empty()) {
        const SDL_GPUSamplerCreateInfo samplerInfo{
            SDL_GPU_FILTER_LINEAR, SDL_GPU_FILTER_LINEAR,
            SDL_GPU_SAMPLERMIPMAPMODE_NEAREST,
            SDL_GPU_SAMPLERADDRESSMODE_REPEAT, SDL_GPU_SAMPLERADDRESSMODE_REPEAT,
            SDL_GPU_SAMPLERADDRESSMODE_REPEAT,
            0.0F, 1.0F, SDL_GPU_COMPAREOP_NEVER, 0.0F, 0.0F,
            false, false, 0, 0, 0
        };
        uploadedSampler = SDL_CreateGPUSampler(device_, &samplerInfo);
        if (uploadedSampler == nullptr) {
            lastError_ = SDL_GetError();
            cleanupUploads();
            sceneInstances_.clear();
            sceneMeshRanges_.clear();
            return false;
        }
    }

    releaseSceneTextures();
    sceneTextures_ = std::move(uploadedTextures);
    sceneSampler_ = uploadedSampler;
    sceneMeshRanges_ = std::move(ranges);
    scenePrimitiveRanges_ = std::move(primitiveRanges);
    sceneMaterials_ = scene.materials;
    sceneInstances_ = scene.instances;
    lastError_.clear();
    return true;
}

bool GpuDeviceContext::renderSceneFrame(const float red, const float green, const float blue,
                                        const float aspectRatio) {
    if (sceneInstances_.empty()) {
        lastError_ = "No GPU scene instances have been uploaded";
        return false;
    }
    return renderFrame(red, green, blue, false, true, aspectRatio);
}

bool GpuDeviceContext::createTrianglePipeline(const SDL_GPUTextureFormat colorFormat) {
    if (trianglePipeline_ != nullptr && pipelineColorFormat_ == colorFormat) {
        return true;
    }
    if (trianglePipeline_ != nullptr) {
        SDL_ReleaseGPUGraphicsPipeline(device_, trianglePipeline_);
        trianglePipeline_ = nullptr;
        pipelineColorFormat_ = SDL_GPU_TEXTUREFORMAT_INVALID;
    }

    const SDL_GPUShaderFormat availableFormats = SDL_GetGPUShaderFormats(device_);
    SDL_GPUShaderFormat shaderFormat = SDL_GPU_SHADERFORMAT_INVALID;
    const char* extension = nullptr;
    if ((availableFormats & SDL_GPU_SHADERFORMAT_DXIL) != 0) {
        shaderFormat = SDL_GPU_SHADERFORMAT_DXIL;
        extension = "dxil";
    } else if ((availableFormats & SDL_GPU_SHADERFORMAT_SPIRV) != 0) {
        shaderFormat = SDL_GPU_SHADERFORMAT_SPIRV;
        extension = "spv";
    } else {
        lastError_ = "The active SDL GPU driver has no packaged DXIL or SPIR-V shader format";
        return false;
    }

    const char* basePath = SDL_GetBasePath();
    if (basePath == nullptr) {
        lastError_ = SDL_GetError();
        return false;
    }
    const std::string shaderDirectory = std::string(basePath) + "shaders/";
    const std::string vertexPath = shaderDirectory + "triangle.vert." + extension;
    const std::string fragmentPath = shaderDirectory + "triangle.frag." + extension;

    size_t vertexSize = 0;
    size_t fragmentSize = 0;
    void* vertexBytes = SDL_LoadFile(vertexPath.c_str(), &vertexSize);
    if (vertexBytes == nullptr) {
        lastError_ = "Could not load vertex shader " + vertexPath + ": " + SDL_GetError();
        return false;
    }
    void* fragmentBytes = SDL_LoadFile(fragmentPath.c_str(), &fragmentSize);
    if (fragmentBytes == nullptr) {
        lastError_ = "Could not load fragment shader " + fragmentPath + ": " + SDL_GetError();
        SDL_free(vertexBytes);
        return false;
    }

    SDL_GPUShaderCreateInfo vertexInfo{};
    vertexInfo.code_size = vertexSize;
    vertexInfo.code = static_cast<const Uint8*>(vertexBytes);
    vertexInfo.entrypoint = "main";
    vertexInfo.format = shaderFormat;
    vertexInfo.stage = SDL_GPU_SHADERSTAGE_VERTEX;

    SDL_GPUShaderCreateInfo fragmentInfo{};
    fragmentInfo.code_size = fragmentSize;
    fragmentInfo.code = static_cast<const Uint8*>(fragmentBytes);
    fragmentInfo.entrypoint = "main";
    fragmentInfo.format = shaderFormat;
    fragmentInfo.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;

    SDL_GPUShader* vertexShader = SDL_CreateGPUShader(device_, &vertexInfo);
    SDL_GPUShader* fragmentShader = SDL_CreateGPUShader(device_, &fragmentInfo);
    SDL_free(vertexBytes);
    SDL_free(fragmentBytes);

    if (vertexShader == nullptr || fragmentShader == nullptr) {
        lastError_ = SDL_GetError();
        if (vertexShader != nullptr) SDL_ReleaseGPUShader(device_, vertexShader);
        if (fragmentShader != nullptr) SDL_ReleaseGPUShader(device_, fragmentShader);
        return false;
    }

    SDL_GPUColorTargetDescription colorDescription{};
    colorDescription.format = colorFormat;

    SDL_GPUGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.vertex_shader = vertexShader;
    pipelineInfo.fragment_shader = fragmentShader;
    pipelineInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pipelineInfo.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    pipelineInfo.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    pipelineInfo.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
    pipelineInfo.rasterizer_state.enable_depth_clip = true;
    pipelineInfo.multisample_state.sample_count = SDL_GPU_SAMPLECOUNT_1;
    pipelineInfo.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
    pipelineInfo.depth_stencil_state.enable_depth_test = true;
    pipelineInfo.depth_stencil_state.enable_depth_write = true;
    pipelineInfo.target_info.color_target_descriptions = &colorDescription;
    pipelineInfo.target_info.num_color_targets = 1;
    pipelineInfo.target_info.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
    pipelineInfo.target_info.has_depth_stencil_target = true;

    trianglePipeline_ = SDL_CreateGPUGraphicsPipeline(device_, &pipelineInfo);
    SDL_ReleaseGPUShader(device_, vertexShader);
    SDL_ReleaseGPUShader(device_, fragmentShader);
    if (trianglePipeline_ == nullptr) {
        lastError_ = SDL_GetError();
        return false;
    }

    pipelineColorFormat_ = colorFormat;
    return true;
}

bool GpuDeviceContext::createMeshPipeline(const SDL_GPUTextureFormat colorFormat) {
    if (meshPipeline_ != nullptr && meshPipelineColorFormat_ == colorFormat) return true;
    if (meshPipeline_ != nullptr) {
        SDL_ReleaseGPUGraphicsPipeline(device_, meshPipeline_);
        meshPipeline_ = nullptr;
    }
    const SDL_GPUShaderFormat formats = SDL_GetGPUShaderFormats(device_);
    SDL_GPUShaderFormat format = SDL_GPU_SHADERFORMAT_INVALID;
    const char* extension = nullptr;
    if (formats & SDL_GPU_SHADERFORMAT_DXIL) {
        format = SDL_GPU_SHADERFORMAT_DXIL;
        extension = "dxil";
    } else if (formats & SDL_GPU_SHADERFORMAT_SPIRV) {
        format = SDL_GPU_SHADERFORMAT_SPIRV;
        extension = "spv";
    } else {
        lastError_ = "No supported packaged shader format for GPU mesh pipeline";
        return false;
    }
    const char* basePath = SDL_GetBasePath();
    if (!basePath) {
        lastError_ = SDL_GetError();
        return false;
    }
    const std::string directory = std::string(basePath) + "shaders/";
    const std::string vertexPath = directory + "mesh.vert." + extension;
    const std::string fragmentPath = directory + "mesh.frag." + extension;
    size_t vertexSize = 0;
    size_t fragmentSize = 0;
    void* vertexBytes = SDL_LoadFile(vertexPath.c_str(), &vertexSize);
    if (!vertexBytes) {
        lastError_ = "Could not load " + vertexPath + ": " + SDL_GetError();
        return false;
    }
    void* fragmentBytes = SDL_LoadFile(fragmentPath.c_str(), &fragmentSize);
    if (!fragmentBytes) {
        lastError_ = "Could not load " + fragmentPath + ": " + SDL_GetError();
        SDL_free(vertexBytes);
        return false;
    }
    SDL_GPUShaderCreateInfo vi{};
    vi.code_size = vertexSize;
    vi.code = static_cast<const Uint8*>(vertexBytes);
    vi.entrypoint = "main";
    vi.format = format;
    vi.stage = SDL_GPU_SHADERSTAGE_VERTEX;
    vi.num_uniform_buffers = 1;
    SDL_GPUShaderCreateInfo fi{};
    fi.code_size = fragmentSize;
    fi.code = static_cast<const Uint8*>(fragmentBytes);
    fi.entrypoint = "main";
    fi.format = format;
    fi.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    fi.num_uniform_buffers = 1;
    fi.num_samplers = 2;
    SDL_GPUShader* vs = SDL_CreateGPUShader(device_, &vi);
    SDL_GPUShader* fs = SDL_CreateGPUShader(device_, &fi);
    SDL_free(vertexBytes);
    SDL_free(fragmentBytes);
    if (!vs || !fs) {
        lastError_ = SDL_GetError();
        if (vs) SDL_ReleaseGPUShader(device_, vs);
        if (fs) SDL_ReleaseGPUShader(device_, fs);
        return false;
    }

    const SDL_GPUVertexBufferDescription bufferDescription{
        0, static_cast<Uint32>(sizeof(GltfVertex)), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0
    };
    const SDL_GPUVertexAttribute attributes[] = {
        {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, static_cast<Uint32>(offsetof(GltfVertex, position))},
        {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, static_cast<Uint32>(offsetof(GltfVertex, normal))},
        {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, static_cast<Uint32>(offsetof(GltfVertex, texcoord))}
    };
    SDL_GPUVertexInputState input{};
    input.vertex_buffer_descriptions = &bufferDescription;
    input.num_vertex_buffers = 1;
    input.vertex_attributes = attributes;
    input.num_vertex_attributes = 3;
    SDL_GPUColorTargetDescription color{};
    color.format = colorFormat;
    SDL_GPUGraphicsPipelineCreateInfo pi{};
    pi.vertex_shader = vs;
    pi.fragment_shader = fs;
    pi.vertex_input_state = input;
    pi.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pi.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    pi.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    pi.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
    pi.rasterizer_state.enable_depth_clip = true;
    pi.multisample_state.sample_count = SDL_GPU_SAMPLECOUNT_1;
    pi.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
    pi.depth_stencil_state.enable_depth_test = true;
    pi.depth_stencil_state.enable_depth_write = true;
    pi.target_info.color_target_descriptions = &color;
    pi.target_info.num_color_targets = 1;
    pi.target_info.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
    pi.target_info.has_depth_stencil_target = true;
    meshPipeline_ = SDL_CreateGPUGraphicsPipeline(device_, &pi);
    SDL_ReleaseGPUShader(device_, vs);
    SDL_ReleaseGPUShader(device_, fs);
    if (!meshPipeline_) {
        lastError_ = SDL_GetError();
        return false;
    }
    meshPipelineColorFormat_ = colorFormat;
    return true;
}

bool GpuDeviceContext::renderFrame(const float red, const float green, const float blue,
                                   const bool drawTriangle, const bool drawMesh, const float aspectRatio) {
    if (!isInitialized()) {
        lastError_ = "GPU device context is not initialized";
        return false;
    }

    // Detect a drawable-size change before acquiring a swapchain image. Waiting
    // for prior GPU work while a new swapchain image is acquired can stall some
    // backends, so resize synchronization happens before command-buffer acquire.
    int drawableWidth = 0;
    int drawableHeight = 0;
    SDL_GetWindowSizeInPixels(window_, &drawableWidth, &drawableHeight);
    if (depthTexture_ != nullptr &&
        (depthWidth_ != static_cast<Uint32>(drawableWidth) ||
         depthHeight_ != static_cast<Uint32>(drawableHeight))) {
        if (!SDL_WaitForGPUIdle(device_)) {
            lastError_ = SDL_GetError();
            return false;
        }
        SDL_ReleaseGPUTexture(device_, depthTexture_);
        depthTexture_ = nullptr;
        depthWidth_ = 0;
        depthHeight_ = 0;
    }

    SDL_GPUCommandBuffer* commandBuffer = SDL_AcquireGPUCommandBuffer(device_);
    if (commandBuffer == nullptr) {
        lastError_ = SDL_GetError();
        return false;
    }

    SDL_GPUTexture* swapchainTexture = nullptr;
    Uint32 width = 0;
    Uint32 height = 0;
    if (!SDL_WaitAndAcquireGPUSwapchainTexture(
            commandBuffer, window_, &swapchainTexture, &width, &height)) {
        lastError_ = SDL_GetError();
        SDL_CancelGPUCommandBuffer(commandBuffer);
        return false;
    }

    // A minimized or otherwise non-drawable window may have no swapchain image.
    if (swapchainTexture == nullptr || width == 0 || height == 0) {
        SDL_CancelGPUCommandBuffer(commandBuffer);
        return true;
    }

    if (depthTexture_ == nullptr || depthWidth_ != width || depthHeight_ != height) {
        const SDL_GPUTextureCreateInfo depthInfo{
            SDL_GPU_TEXTURETYPE_2D,
            SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
            SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
            width,
            height,
            1,
            1,
            SDL_GPU_SAMPLECOUNT_1,
            0
        };
        SDL_GPUTexture* replacement = SDL_CreateGPUTexture(device_, &depthInfo);
        if (replacement == nullptr) {
            lastError_ = SDL_GetError();
            SDL_SubmitGPUCommandBuffer(commandBuffer);
            return false;
        }

        // Any previous depth image was retired before acquiring this frame.
        depthTexture_ = replacement;
        depthWidth_ = width;
        depthHeight_ = height;
    }

    const SDL_GPUTextureFormat colorFormat = SDL_GetGPUSwapchainTextureFormat(device_, window_);
    if (drawTriangle && !createTrianglePipeline(colorFormat)) {
        SDL_SubmitGPUCommandBuffer(commandBuffer);
        return false;
    }
    if (drawMesh && (!meshVertexBuffer_ || !meshIndexBuffer_ || meshIndexCount_ == 0 ||
                     !createMeshPipeline(colorFormat))) {
        if (lastError_.empty()) lastError_ = "No GPU mesh has been uploaded";
        SDL_SubmitGPUCommandBuffer(commandBuffer);
        return false;
    }

    SDL_GPUColorTargetInfo colorTarget{};
    colorTarget.texture = swapchainTexture;
    colorTarget.clear_color = {red, green, blue, 1.0F};
    colorTarget.load_op = SDL_GPU_LOADOP_CLEAR;
    colorTarget.store_op = SDL_GPU_STOREOP_STORE;

    SDL_GPUDepthStencilTargetInfo depthTarget{};
    depthTarget.texture = depthTexture_;
    depthTarget.clear_depth = 1.0F;
    depthTarget.load_op = SDL_GPU_LOADOP_CLEAR;
    depthTarget.store_op = SDL_GPU_STOREOP_DONT_CARE;
    depthTarget.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
    depthTarget.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;

    SDL_GPURenderPass* renderPass =
        SDL_BeginGPURenderPass(commandBuffer, &colorTarget, 1, &depthTarget);
    if (renderPass == nullptr) {
        lastError_ = SDL_GetError();
        SDL_SubmitGPUCommandBuffer(commandBuffer);
        return false;
    }

    if (drawTriangle) {
        SDL_BindGPUGraphicsPipeline(renderPass, trianglePipeline_);
        SDL_DrawGPUPrimitives(renderPass, 3, 1, 0, 0);
    }
    if (drawMesh) {
        // Diagnostic perspective camera: right-handed, Y-up, looking down -Z.
        // glTF node matrices are column-major; the shader uniform is row-major.
        constexpr float nearPlane = 0.1F;
        constexpr float farPlane = 100.0F;
        constexpr float cameraZ = 3.0F;
        constexpr float verticalFovRadians = 1.0471975512F;
        const float safeAspect = aspectRatio > 0.001F ? aspectRatio : (16.0F / 9.0F);
        const float focalLength = 1.0F / std::tan(verticalFovRadians * 0.5F);
        const float depthScale = farPlane / (nearPlane - farPlane);
        const float depthOffset = (farPlane * nearPlane) / (nearPlane - farPlane);
        const float projection[16] = {
            focalLength / safeAspect, 0.0F, 0.0F, 0.0F,
            0.0F, focalLength, 0.0F, 0.0F,
            0.0F, 0.0F, depthScale, depthOffset - depthScale * cameraZ,
            0.0F, 0.0F, -1.0F, cameraZ
        };
        SDL_BindGPUGraphicsPipeline(renderPass, meshPipeline_);
        const SDL_GPUBufferBinding vertexBinding{meshVertexBuffer_, 0};
        const SDL_GPUBufferBinding indexBinding{meshIndexBuffer_, 0};
        SDL_BindGPUVertexBuffers(renderPass, 0, &vertexBinding, 1);
        SDL_BindGPUIndexBuffer(renderPass, &indexBinding, SDL_GPU_INDEXELEMENTSIZE_32BIT);

        if (!sceneInstances_.empty()) {
            for (const GltfMeshInstance& instance : sceneInstances_) {
                const MeshRange& meshRange = sceneMeshRanges_[instance.meshIndex];
                float transformUniform[48]{};
                float* modelViewProjection = transformUniform;
                float* normalMatrix = transformUniform + 16;
                float* modelMatrix = transformUniform + 32;
                for (int row = 0; row < 4; ++row) {
                    for (int column = 0; column < 4; ++column) {
                        float value = 0.0F;
                        for (int k = 0; k < 4; ++k) {
                            value += projection[row * 4 + k] *
                                     instance.worldTransform[column * 4 + k];
                        }
                        modelViewProjection[row * 4 + column] = value;
                    }
                }

                // Build inverse-transpose of the glTF instance's linear transform
                // so non-uniform node scaling does not distort lighting normals.
                const auto& world = instance.worldTransform;
                const float a = world[0], b = world[4], c = world[8];
                const float d = world[1], e = world[5], f = world[9];
                const float g = world[2], h = world[6], i = world[10];
                const float c00 = e * i - f * h;
                const float c01 = f * g - d * i;
                const float c02 = d * h - e * g;
                const float c10 = c * h - b * i;
                const float c11 = a * i - c * g;
                const float c12 = b * g - a * h;
                const float c20 = b * f - c * e;
                const float c21 = c * d - a * f;
                const float c22 = a * e - b * d;
                const float determinant = a * c00 + b * c01 + c * c02;
                if (!std::isfinite(determinant) || std::abs(determinant) < 1.0e-8F) {
                    lastError_ = "GPU scene instance has a singular normal transform";
                    SDL_EndGPURenderPass(renderPass);
                    SDL_SubmitGPUCommandBuffer(commandBuffer);
                    return false;
                }
                const float inverseDeterminant = 1.0F / determinant;
                normalMatrix[0] = c00 * inverseDeterminant;
                normalMatrix[1] = c01 * inverseDeterminant;
                normalMatrix[2] = c02 * inverseDeterminant;
                normalMatrix[4] = c10 * inverseDeterminant;
                normalMatrix[5] = c11 * inverseDeterminant;
                normalMatrix[6] = c12 * inverseDeterminant;
                normalMatrix[8] = c20 * inverseDeterminant;
                normalMatrix[9] = c21 * inverseDeterminant;
                normalMatrix[10] = c22 * inverseDeterminant;
                normalMatrix[15] = 1.0F;
                for (int row = 0; row < 4; ++row) {
                    for (int column = 0; column < 4; ++column) {
                        modelMatrix[row * 4 + column] =
                            instance.worldTransform[column * 4 + row];
                    }
                }
                SDL_PushGPUVertexUniformData(commandBuffer, 0, transformUniform,
                                             static_cast<Uint32>(sizeof(transformUniform)));

                for (Uint32 primitiveOffset = 0;
                     primitiveOffset < meshRange.primitiveCount; ++primitiveOffset) {
                    const PrimitiveRange& primitive =
                        scenePrimitiveRanges_[meshRange.firstPrimitive + primitiveOffset];
                    float materialUniform[12] = {1.0F, 1.0F, 1.0F, 1.0F,
                                                 0.0F, 1.0F, 1.0F, 0.0F,
                                                 1.0F, 0.0F, 0.0F, 0.0F};
                    SDL_GPUTexture* selectedTexture = fallbackWhiteTexture_;
                    SDL_GPUTexture* selectedNormalTexture = fallbackWhiteTexture_;
                    if (primitive.materialIndex >= 0) {
                        const GltfMaterial& material =
                            sceneMaterials_[static_cast<size_t>(primitive.materialIndex)];
                        for (int component = 0; component < 4; ++component) {
                            materialUniform[component] = material.baseColorFactor[component];
                        }
                        materialUniform[5] = material.metallicFactor;
                        materialUniform[6] = material.roughnessFactor;
                        if (material.baseColorImageIndex >= 0 &&
                            static_cast<size_t>(material.baseColorImageIndex) < sceneTextures_.size()) {
                            selectedTexture =
                                sceneTextures_[static_cast<size_t>(material.baseColorImageIndex)];
                            materialUniform[4] = 1.0F;
                        }
                        if (material.normalImageIndex >= 0 &&
                            static_cast<size_t>(material.normalImageIndex) < sceneTextures_.size()) {
                            selectedNormalTexture =
                                sceneTextures_[static_cast<size_t>(material.normalImageIndex)];
                            materialUniform[7] = 1.0F;
                            materialUniform[8] = material.normalTextureScale;
                        }
                    }
                    SDL_PushGPUFragmentUniformData(commandBuffer, 0, materialUniform,
                                                   static_cast<Uint32>(sizeof(materialUniform)));
                    SDL_GPUSampler* activeSampler =
                        sceneSampler_ != nullptr ? sceneSampler_ : fallbackSampler_;
                    if (selectedTexture != nullptr && activeSampler != nullptr) {
                        const SDL_GPUTextureSamplerBinding textureBindings[] = {
                            {selectedTexture, activeSampler},
                            {selectedNormalTexture, activeSampler}
                        };
                        SDL_BindGPUFragmentSamplers(renderPass, 0, textureBindings, 2);
                    }
                    SDL_DrawGPUIndexedPrimitives(renderPass, primitive.indexCount, 1,
                                                 primitive.firstIndex, primitive.vertexOffset, 0);
                }
            }
        } else {
            const float defaultMaterial[12] = {1.0F, 1.0F, 1.0F, 1.0F,
                                               0.0F, 1.0F, 1.0F, 0.0F,
                                               1.0F, 0.0F, 0.0F, 0.0F};
            float transformUniform[48]{};
            for (int component = 0; component < 16; ++component) {
                transformUniform[component] = projection[component];
            }
            transformUniform[16] = 1.0F;
            transformUniform[21] = 1.0F;
            transformUniform[26] = 1.0F;
            transformUniform[31] = 1.0F;
            transformUniform[32] = 1.0F;
            transformUniform[37] = 1.0F;
            transformUniform[42] = 1.0F;
            transformUniform[47] = 1.0F;
            SDL_PushGPUVertexUniformData(commandBuffer, 0, transformUniform,
                                         static_cast<Uint32>(sizeof(transformUniform)));
            SDL_PushGPUFragmentUniformData(commandBuffer, 0, defaultMaterial,
                                           static_cast<Uint32>(sizeof(defaultMaterial)));
            SDL_DrawGPUIndexedPrimitives(renderPass, meshIndexCount_, 1, 0, 0, 0);
        }
    }
    SDL_EndGPURenderPass(renderPass);
    if (!SDL_SubmitGPUCommandBuffer(commandBuffer)) {
        lastError_ = SDL_GetError();
        return false;
    }

    lastError_.clear();
    return true;
}

bool GpuDeviceContext::isInitialized() const noexcept {
    return device_ != nullptr && window_ != nullptr;
}

const char* GpuDeviceContext::driverName() const noexcept {
    return device_ != nullptr ? SDL_GetGPUDeviceDriver(device_) : nullptr;
}

SDL_GPUShaderFormat GpuDeviceContext::supportedShaderFormats() const noexcept {
    return device_ != nullptr ? SDL_GetGPUShaderFormats(device_) : SDL_GPU_SHADERFORMAT_INVALID;
}

const std::string& GpuDeviceContext::lastError() const noexcept {
    return lastError_;
}

} // namespace sumy
