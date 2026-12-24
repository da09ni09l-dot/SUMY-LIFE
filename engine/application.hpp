#pragma once

#include <string_view>

namespace sumy {

class Application final {
public:
    explicit Application(std::string_view title);
    int run(bool gpuClearTest = false, bool gpuTriangleTest = false, bool gpuMeshTest = false,
            std::string_view gpuModelPath = {}, std::string_view gpuScenePath = {});

private:
    std::string_view title_;
};

} // namespace sumy
