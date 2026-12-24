#include "engine/assets/gltf_asset_loader.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

int main() {
    const auto path = std::filesystem::temp_directory_path() / "sumy_gltf_loader_test.gltf";
    const std::string document = R"GLTF({
  "asset": {"version": "2.0", "generator": "SUMY-LIFE test"},
  "buffers": [{"uri": "data:application/octet-stream;base64,AAAAvwAAAAAAAAAAAAAAPwAAAAAAAAAAAAAAAAAAgD8AAAAAAAAAAAAAAAAAAIA/AAAAAAAAAAAAAIA/AAAAAAAAAAAAAIA/AAAAAAAAAAAAAIA/AAAAAAAAAD8AAIA/AAABAAIA", "byteLength": 102}],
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
  "meshes": [{"primitives": [{
    "attributes": {"POSITION": 0, "NORMAL": 1, "TEXCOORD_0": 2},
    "indices": 3
  }]}]
})GLTF";

    {
        std::ofstream output(path, std::ios::binary);
        if (!output || !(output << document)) {
            std::cerr << "Failed to write temporary glTF fixture\\n";
            return 1;
        }
    }

    sumy::GltfAssetLoader loader;
    sumy::GltfMeshData mesh;
    std::string error;
    if (!loader.loadGeometry(path, mesh, error)) {
        std::cerr << "glTF geometry load failed: " << error << '\\n';
        std::filesystem::remove(path);
        return 2;
    }
    std::filesystem::remove(path);

    if (mesh.vertices.size() != 3 || mesh.indices.size() != 3 ||
        mesh.indices[0] != 0 || mesh.indices[1] != 1 || mesh.indices[2] != 2 ||
        mesh.vertices[1].position[0] < 0.49F ||
        mesh.vertices[2].texcoord[1] < 0.99F ||
        mesh.vertices[0].normal[2] < 0.99F) {
        std::cerr << "Loaded glTF geometry did not match the fixture expectations\\n";
        return 3;
    }

    std::cout << "glTF geometry loader test passed: 3 vertices, 3 indices, normals and UVs\\n";
    return 0;
}
