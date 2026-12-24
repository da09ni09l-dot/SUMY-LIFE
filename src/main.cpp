#include "engine/application.hpp"

#include <string_view>

int main(const int argc, char* argv[]) {
    bool gpuClearTest = false;
    bool gpuTriangleTest = false;
    bool gpuMeshTest = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string_view{argv[i]} == "--gpu-clear-test") {
            gpuClearTest = true;
        } else if (std::string_view{argv[i]} == "--gpu-triangle-test") {
            gpuTriangleTest = true;
        } else if (std::string_view{argv[i]} == "--gpu-mesh-test") {
            gpuMeshTest = true;
        }
    }

    sumy::Application game{"SUMY-LIFE"};
    return game.run(gpuClearTest, gpuTriangleTest, gpuMeshTest);
}
