#pragma once

#include <string_view>

namespace sumy {

class Application final {
public:
    explicit Application(std::string_view title);
    int run(bool gpuClearTest = false, bool gpuTriangleTest = false, bool gpuMeshTest = false);

private:
    std::string_view title_;
};

} // namespace sumy
