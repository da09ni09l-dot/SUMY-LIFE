#include "engine/assets/gltf_asset_loader.hpp"
#include "engine/assets/image_decoder.hpp"

#include <cmath>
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
    "indices": 3,
    "material": 0
  }]}],
  "images": [
    {"uri": "data:image/png;base64,AQIDBA=="},
    {"uri": "data:image/png;base64,AQIDBA=="}
  ],
  "textures": [{"source": 0}, {"source": 1}],
  "materials": [{
    "pbrMetallicRoughness": {
      "baseColorFactor": [0.8, 0.4, 0.2, 1.0],
      "metallicFactor": 0.25,
      "roughnessFactor": 0.6,
      "baseColorTexture": {"index": 0}
    },
    "normalTexture": {"index": 1, "scale": 0.75}
  }]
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
    const auto instancedPath = directory / "sumy_gltf_loader_instanced_test.gltf";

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
        mesh.vertices[0].position[0] < 0.99F || mesh.vertices[0].position[0] > 1.01F ||
        mesh.vertices[0].position[1] < 2.99F || mesh.vertices[0].position[1] > 3.01F ||
        mesh.vertices[1].position[0] < 2.99F ||
        mesh.vertices[2].texcoord[1] < 0.99F ||
        mesh.vertices[0].normal[0] < 0.446F ||
        mesh.vertices[0].normal[0] > 0.448F ||
        mesh.vertices[0].normal[1] < 0.893F ||
        mesh.vertices[0].normal[1] > 0.895F ||
        std::abs(mesh.vertices[0].normal[2]) > 0.001F) {
        std::cerr << "Loaded glTF geometry did not match the fixture expectations\n";
        return 3;
    }

    // Two nodes reference the same source mesh. The scene API must keep one
    // geometry allocation and expose two independently transformed instances.
    std::string instanced = fixture;
    const std::string nodes = R"("nodes": [{"translation": [2, 0, 0], "children": [1]}, {"translation": [0, 3, 0], "scale": [2, 1, 1], "mesh": 0}])";
    const auto nodesPosition = instanced.find(nodes);
    if (nodesPosition == std::string::npos) {
        std::cerr << "Could not locate nodes in instancing fixture\n";
        return 4;
    }
    instanced.replace(nodesPosition, nodes.size(),
        R"("nodes": [{"translation": [2, 0, 0], "children": [1]}, {"translation": [0, 3, 0], "scale": [2, 1, 1], "mesh": 0}, {"translation": [0, 0, 4], "mesh": 0}])");
    const std::string roots = R"("scenes": [{"nodes": [0]}])";
    const auto rootsPosition = instanced.find(roots);
    if (rootsPosition == std::string::npos) {
        std::cerr << "Could not locate scene roots in instancing fixture\n";
        return 5;
    }
    instanced.replace(rootsPosition, roots.size(), R"("scenes": [{"nodes": [0, 2]}])");
    if (!writeFixture(instancedPath, instanced)) {
        std::cerr << "Failed to write instanced glTF fixture\n";
        return 6;
    }
    sumy::GltfSceneData scene;
    error.clear();
    if (!loader.loadScene(instancedPath, scene, error)) {
        std::cerr << "glTF scene load failed: " << error << '\n';
        std::filesystem::remove(instancedPath);
        return 7;
    }
    std::filesystem::remove(instancedPath);
    if (scene.meshes.size() != 1 || scene.instances.size() != 2 ||
        scene.materials.size() != 1 ||
        scene.images.size() != 2 ||
        scene.images[0].mimeType != "image/png" ||
        scene.images[0].encodedBytes != std::vector<std::uint8_t>({1, 2, 3, 4}) ||
        scene.materials[0].baseColorImageIndex != 0 ||
        scene.materials[0].normalImageIndex != 1 ||
        std::abs(scene.materials[0].normalTextureScale - 0.75F) > 0.001F ||
        scene.images[0].linearData || !scene.images[1].linearData ||
        std::abs(scene.materials[0].baseColorFactor[0] - 0.8F) > 0.001F ||
        std::abs(scene.materials[0].baseColorFactor[1] - 0.4F) > 0.001F ||
        std::abs(scene.materials[0].metallicFactor - 0.25F) > 0.001F ||
        std::abs(scene.materials[0].roughnessFactor - 0.6F) > 0.001F ||
        scene.meshes[0].primitives.size() != 1 ||
        scene.meshes[0].primitives[0].materialIndex != 0 ||
        scene.meshes[0].primitives[0].firstIndex != 0 ||
        scene.meshes[0].primitives[0].indexCount != 3 ||
        scene.instances[0].meshIndex != scene.instances[1].meshIndex ||
        scene.meshes[0].vertices.size() != 3 || scene.meshes[0].indices.size() != 3 ||
        std::abs(scene.instances[0].worldTransform[12] - 2.0F) > 0.001F ||
        std::abs(scene.instances[0].worldTransform[13] - 3.0F) > 0.001F ||
        std::abs(scene.instances[1].worldTransform[14] - 4.0F) > 0.001F) {
        std::cerr << "glTF scene material, primitive range, or shared-instance data was incorrect\n";
        return 8;
    }

    // One glTF image cannot be sampled as both sRGB base color and linear normal data.
    std::string conflictingTextureFixture = fixture;
    const std::string normalTextureIndex = R"("normalTexture": {"index": 1, "scale": 0.75})";
    const auto normalTexturePosition = conflictingTextureFixture.find(normalTextureIndex);
    if (normalTexturePosition == std::string::npos) return 20;
    conflictingTextureFixture.replace(normalTexturePosition, normalTextureIndex.size(),
                                      R"("normalTexture": {"index": 0, "scale": 0.75})");
    const auto conflictingPath = directory / "sumy_gltf_loader_conflicting_texture_test.gltf";
    if (!writeFixture(conflictingPath, conflictingTextureFixture)) return 21;
    sumy::GltfSceneData conflictingScene;
    error.clear();
    const bool conflictingAccepted = loader.loadScene(conflictingPath, conflictingScene, error);
    std::filesystem::remove(conflictingPath);
    if (conflictingAccepted || !conflictingScene.images.empty() || error.empty()) {
        std::cerr << "Image shared between base-color and normal-map slots was not rejected cleanly\n";
        return 22;
    }

    // External URI image files are resolved relative to the glTF document.
    const auto externalImagePath = directory / "sumy_gltf_test_texture.png";
    {
        std::ofstream imageFile(externalImagePath, std::ios::binary);
        const char bytes[] = {5, 6, 7, 8};
        imageFile.write(bytes, sizeof(bytes));
    }
    std::string externalFixture = fixture;
    externalFixture.replace(externalFixture.find("data:image/png;base64,AQIDBA=="),
                            std::string("data:image/png;base64,AQIDBA==").size(),
                            externalImagePath.filename().string());
    const auto externalPath = directory / "sumy_gltf_loader_external_test.gltf";
    if (!writeFixture(externalPath, externalFixture)) return 9;
    sumy::GltfSceneData externalScene;
    error.clear();
    const bool externalLoaded = loader.loadScene(externalPath, externalScene, error);
    std::filesystem::remove(externalPath);
    std::filesystem::remove(externalImagePath);
    if (!externalLoaded || externalScene.images.size() != 2 ||
        externalScene.images[0].mimeType != "image/png" ||
        externalScene.images[0].encodedBytes != std::vector<std::uint8_t>({5, 6, 7, 8})) {
        std::cerr << "External glTF image extraction failed: " << error << '\n';
        return 10;
    }

    // BufferView-backed images share the already-loaded glTF binary buffer.
    std::string bufferViewFixture = fixture;
    const std::string lastView = R"({"buffer": 0, "byteOffset": 96, "byteLength": 6})";
    const auto lastViewPosition = bufferViewFixture.find(lastView);
    if (lastViewPosition == std::string::npos) return 11;
    bufferViewFixture.replace(lastViewPosition, lastView.size(),
        lastView + R"(, {"buffer": 0, "byteOffset": 0, "byteLength": 4})");
    const std::string dataImage = R"({"uri": "data:image/png;base64,AQIDBA=="})";
    const auto dataImagePosition = bufferViewFixture.find(dataImage);
    if (dataImagePosition == std::string::npos) return 12;
    bufferViewFixture.replace(dataImagePosition, dataImage.size(),
        R"({"bufferView": 4, "mimeType": "image/png"})");
    const auto bufferViewPath = directory / "sumy_gltf_loader_buffer_view_test.gltf";
    if (!writeFixture(bufferViewPath, bufferViewFixture)) return 13;
    sumy::GltfSceneData bufferViewScene;
    error.clear();
    const bool bufferViewLoaded = loader.loadScene(bufferViewPath, bufferViewScene, error);
    std::filesystem::remove(bufferViewPath);
    if (!bufferViewLoaded || bufferViewScene.images.size() != 2 ||
        bufferViewScene.images[0].mimeType != "image/png" ||
        bufferViewScene.images[0].encodedBytes.size() != 4) {
        std::cerr << "BufferView glTF image extraction failed: " << error << '\n';
        return 14;
    }

    // Invalid base64 padding must be rejected and must not leave partial image bytes.
    std::string invalidImageFixture = fixture;
    const std::string validImageUri = "data:image/png;base64,AQIDBA==";
    const auto imageUriPosition = invalidImageFixture.find(validImageUri);
    if (imageUriPosition == std::string::npos) return 15;
    invalidImageFixture.replace(imageUriPosition, validImageUri.size(),
                                "data:image/png;base64,AQ=DBA==");
    const auto invalidImagePath = directory / "sumy_gltf_loader_invalid_image_test.gltf";
    if (!writeFixture(invalidImagePath, invalidImageFixture)) return 16;
    sumy::GltfSceneData invalidImageScene;
    error.clear();
    const bool invalidImageAccepted = loader.loadScene(invalidImagePath, invalidImageScene, error);
    std::filesystem::remove(invalidImagePath);
    if (invalidImageAccepted || !invalidImageScene.images.empty() || error.empty()) {
        std::cerr << "Malformed glTF image base64 was not rejected cleanly: " << error << '\\n';
        return 17;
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

    // Decode a known-good 1x1 RGBA PNG and reject corrupt image bytes.
    const std::vector<std::uint8_t> tinyPng = {
        137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,
        0,0,0,1,0,0,0,1,8,6,0,0,0,31,21,196,137,
        0,0,0,13,73,68,65,84,120,156,99,248,207,192,240,31,
        0,5,0,1,255,137,153,61,29,0,0,0,0,73,69,78,68,174,66,96,130
    };
    sumy::DecodedImage decoded;
    error.clear();
    if (!sumy::decodeImageRgba8(tinyPng, decoded, error) ||
        decoded.width != 1 || decoded.height != 1 ||
        decoded.rgba != std::vector<std::uint8_t>({255, 0, 0, 255})) {
        std::cerr << "Valid PNG decode failed: " << error << '\n';
        return 18;
    }
    error.clear();
    if (sumy::decodeImageRgba8(std::vector<std::uint8_t>({1, 2, 3, 4}), decoded, error) ||
        decoded.width != 0 || decoded.height != 0 || !decoded.rgba.empty() || error.empty()) {
        std::cerr << "Corrupt image data was not rejected cleanly\n";
        return 19;
    }

        std::cout << "glTF geometry and image decoder tests passed\n";
    return 0;
}
