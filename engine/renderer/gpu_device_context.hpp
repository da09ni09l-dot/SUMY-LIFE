#pragma once

#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_video.h>

#include <string>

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

    [[nodiscard]] bool isInitialized() const noexcept;
    [[nodiscard]] const char* driverName() const noexcept;
    [[nodiscard]] SDL_GPUShaderFormat supportedShaderFormats() const noexcept;
    [[nodiscard]] const std::string& lastError() const noexcept;

private:
    SDL_GPUDevice* device_{nullptr};
    SDL_Window* window_{nullptr};
    std::string lastError_;
};

} // namespace sumy
