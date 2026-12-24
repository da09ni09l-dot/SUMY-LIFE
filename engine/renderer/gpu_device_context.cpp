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
        return;
    }

    // Ensure no submitted work still references resources before releasing
    // the window's swapchain and destroying the device.
    SDL_WaitForGPUIdle(device_);
    if (window_ != nullptr) {
        SDL_ReleaseWindowFromGPUDevice(device_, window_);
    }
    SDL_DestroyGPUDevice(device_);
    device_ = nullptr;
    window_ = nullptr;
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
