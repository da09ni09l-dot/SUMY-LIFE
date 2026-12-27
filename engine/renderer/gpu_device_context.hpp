#pragma once

#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_video.h>

#include "engine/assets/gltf_asset_loader.hpp"

#include <string>
#include <vector>

namespace sumy {

// Owns the SDL GPU device and its claim on the application window.
// Rendering resources and frame submission are added in later milestones.
class GpuDeviceContext final {
public:
    GpuDeviceContext() = default;
    ~GpuDeviceContext();

    GpuDeviceContext(const GpuDeviceContext&) = delete;
    GpuDeviceContext& operator=(const GpuDeviceContext&) = delete;

    bool initialize(SDL_Window* window, bool debugMode = false,
                    const char* preferredDriver = nullptr);
    void shutdown() noexcept;

    // Clears the acquired swapchain image and a matching depth target through a GPU render pass.
    // Returns false on an SDL GPU error; a minimized window is treated as a skipped frame.
    bool renderClearFrame(float red, float green, float blue);
    bool renderTriangleFrame(float red, float green, float blue);
    bool uploadMesh(const GltfMeshData& mesh);
    bool uploadScene(const GltfSceneData& scene);
    bool renderMeshFrame(float red, float green, float blue, float aspectRatio);
    bool renderSceneFrame(float red, float green, float blue, float aspectRatio);

    [[nodiscard]] bool isInitialized() const noexcept;
    [[nodiscard]] const char* driverName() const noexcept;
    [[nodiscard]] SDL_GPUShaderFormat supportedShaderFormats() const noexcept;
    [[nodiscard]] const std::string& lastError() const noexcept;

private:
    bool renderFrame(float red, float green, float blue, bool drawTriangle, bool drawMesh,
                     float aspectRatio = 16.0F / 9.0F);
    bool createTrianglePipeline(SDL_GPUTextureFormat colorFormat);
    bool createMeshPipeline(SDL_GPUTextureFormat colorFormat);
    void releaseSceneTextures() noexcept;

    SDL_GPUDevice* device_{nullptr};
    SDL_Window* window_{nullptr};
    SDL_GPUTexture* depthTexture_{nullptr};
    SDL_GPUTexture* fallbackWhiteTexture_{nullptr};
    SDL_GPUSampler* fallbackSampler_{nullptr};
    SDL_GPUGraphicsPipeline* trianglePipeline_{nullptr};
    SDL_GPUGraphicsPipeline* meshPipeline_{nullptr};
    SDL_GPUBuffer* meshVertexBuffer_{nullptr};
    SDL_GPUBuffer* meshIndexBuffer_{nullptr};
    std::vector<SDL_GPUTexture*> sceneTextures_;
    SDL_GPUSampler* sceneSampler_{nullptr};
    Uint32 meshIndexCount_{0};
    struct MeshRange { Uint32 firstPrimitive; Uint32 primitiveCount; };
    struct PrimitiveRange { Uint32 firstIndex; Uint32 indexCount; Sint32 vertexOffset; Sint32 materialIndex; };
    std::vector<MeshRange> sceneMeshRanges_;
    std::vector<PrimitiveRange> scenePrimitiveRanges_;
    std::vector<GltfMaterial> sceneMaterials_;
    std::vector<GltfMeshInstance> sceneInstances_;
    SDL_GPUTextureFormat pipelineColorFormat_{SDL_GPU_TEXTUREFORMAT_INVALID};
    SDL_GPUTextureFormat meshPipelineColorFormat_{SDL_GPU_TEXTUREFORMAT_INVALID};
    Uint32 depthWidth_{0};
    Uint32 depthHeight_{0};
    std::string lastError_;
};

} // namespace sumy
