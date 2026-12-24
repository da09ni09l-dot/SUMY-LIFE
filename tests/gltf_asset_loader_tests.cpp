#include "engine/assets/gltf_asset_loader.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace {

const std::string fixture = R"GLTF({
  "asset": {"version": "2.0", "generator": "SUMY-LIFE test"},
  "buffers": [{"uri": "data:application/octet-stream;base64,AAAAvwAAAAAAAAAAAAAAPwAAAAAAAAAAAAAAAAAAgD8AAAAA8wQ1P/MENT8AAAAA8wQ1P/MENT8AAAAA8wQ1P/MENT8AAAAAAAAAAAAAAAAAAIA/AAAAAAAAAD8AAIA/AAABAAIA", "byteLength": 102}],
  "bufferViews": [
    {"buffer": 0, "byteOffset": 0, "byteLength": 36},
    {"buffer": 0, "byteOffset": 36, "byteLength": 36},
    {"buffer": 0, "byteOffset": 72, "byteLength": 24},
    {"buffer": 0, "byteOffset": 96, "byteLength": 6}
  ],
  "accessors": [
    {"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3", "min": [-0.5, 0, 0], "max": [0.5, 1, 0]},
    {"bufferView": 1, "componentType": 5126, "count": 3, "type": "VEC3"},
    {"bufferView": 2, "componentType": 5126, "count": 3, "type": "VEC2"},
    {"bufferView": 3, "componentType": 5123, "count": 3, "type": "SCALAR"}
  ],
  "nodes": [{"translation": [2, 0, 0], "children": [1]}, {"translation": [0, 3, 0], "scale": [2, 1, 1], "mesh": 0}],
  "scenes": [{"nodes": [0]}],
  "scene": 0,
  "meshes": [{"primitives": [{
    "attributes": {"POSITION": 0, "NORMAL": 1, "TEXCOORD_0": 2},
    "indices": 3
  }]}]
})GLTF";

bool writeFixture(const std::filesystem::path& path, const std::string& document) {
    std::ofstream output(path, std::ios::binary);
    return output && static_cast<bool>(output << document);
}

} // namespace

int main() {
    const auto directory = std::filesystem::temp_directory_path();
    const auto validPath = directory / "sumy_gltf_loader_valid_test.gltf";
    const auto invalidPath = directory / "sumy_gltf_loader_invalid_test.gltf";

    if (!writeFixture(validPath, fixture)) {
        std::cerr << "Failed to write valid temporary glTF fixture\n";
        return 1;
    }

    sumy::GltfAssetLoader loader;
    sumy::GltfMeshData mesh;
    std::string error;
    if (!loader.loadGeometry(validPath, mesh, error)) {
        std::cerr << "glTF geometry load failed: " << error << '\n';
        std::filesystem::remove(validPath);
        return 2;
    }
    std::filesystem::remove(validPath);

    if (mesh.vertices.size() != 3 || mesh.indices.size() != 3 ||
        mesh.indices[0] != 0 || mesh.indices[1] != 1 || mesh.indices[2] != 2 ||
        mesh.vertices[0].position[0] < 1.49F || mesh.vertices[0].position[0] > 1.51F ||
        mesh.vertices[0].position[1] < 2.99F || mesh.vertices[0].position[1] > 3.01F ||
        mesh.vertices[1].position[0] < 2.49F ||
        mesh.vertices[2].texcoord[1] < 0.99F ||
        mesh.vertices[0].normal[0] < 0.446F ||
        mesh.vertices[0].normal[0] > 0.448F ||
        mesh.vertices[0].normal[1] < 0.893F ||
        mesh.vertices[0].normal[1] > 0.895F ||
        std::abs(mesh.vertices[0].normal[2]) > 0.001F) {
        std::cerr << "Loaded glTF geometry did not match the fixture expectations\n";
        return 3;
    }

    std::string malformed = fixture;
    const std::string normalAccessor = R"("bufferView": 1, "componentType": 5126, "count": 3, "type": "VEC3")";
    const auto accessorPosition = malformed.find(normalAccessor);
    if (accessorPosition == std::string::npos) {
        std::cerr << "Could not locate NORMAL accessor in test fixture\n";
        return 4;
    }
    malformed.replace(accessorPosition, normalAccessor.size(),
        R"("bufferView": 1, "componentType": 5126, "count": 2, "type": "VEC3")");
    if (!writeFixture(invalidPath, malformed)) {
        std::cerr << "Failed to write malformed temporary glTF fixture\n";
        return 5;
    }

    mesh.vertices.resize(1);
    mesh.indices = {0, 0, 0};
    error.clear();
    const bool malformedAccepted = loader.loadGeometry(invalidPath, mesh, error);
    std::filesystem::remove(invalidPath);
    if (malformedAccepted || !mesh.vertices.empty() || !mesh.indices.empty() || error.empty()) {
        std::cerr << "Mismatched glTF NORMAL accessor was not rejected cleanly\n";
        return 6;
    }

    std::cout << "glTF geometry tests passed: valid indexed mesh and malformed attribute rejection\n";
    return 0;
}
