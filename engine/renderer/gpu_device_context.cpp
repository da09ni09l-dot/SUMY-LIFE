#include "engine/renderer/gpu_device_context.hpp"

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
