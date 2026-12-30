# GPU Renderer Implementation Notes

## Goal

Replace the CPU-projected triangle path with a real GPU pipeline incrementally, while keeping the existing renderer available as a fallback until the new path is verified.

## API baseline

The project currently pins SDL 3.2.10. The GPU implementation must use APIs available in that release; do not copy newer SDL 3.6-only APIs such as `SDL_BeginGPURenderPass2` or `SDL_CreateGPUShader2`.

The SDL3 GPU workflow for the pinned API is:

1. Create an `SDL_GPUDevice` with `SDL_CreateGPUDevice`, declaring the shader binary formats the build will ship.
2. Claim the application window with `SDL_ClaimWindowForGPUDevice`.
3. Query the swapchain format with `SDL_GetGPUSwapchainTextureFormat`.
4. Create a depth texture with `SDL_CreateGPUTexture` and `SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET`.
5. Per frame, acquire a command buffer and swapchain texture using `SDL_AcquireGPUCommandBuffer` and `SDL_WaitAndAcquireGPUSwapchainTexture`.
6. Begin a render pass with `SDL_BeginGPURenderPass`, supplying both color and depth/stencil targets.
7. Bind a graphics pipeline and vertex buffers, issue draw calls, end the pass, and submit the command buffer.
8. On shutdown, wait for GPU work, release owned GPU resources, release the window claim, and destroy the device.

## Shader and backend strategy

SDL GPU does not compile GLSL/HLSL source at runtime through `SDL_CreateGPUShader`; it consumes shader binaries matching the selected backend. The renderer therefore needs a deliberate shader asset pipeline.

Initial Windows targets:
- Direct3D 12 with DXIL shader binaries.
- Vulkan with SPIR-V shader binaries where the driver supports it.

The device should select a backend compatible with the shader formats actually packaged. Backend choice and shader availability must be logged. A fallback path must remain available if device creation or window claiming fails.

## First triangle shader pipeline

The repository now contains a minimal HLSL vertex/fragment pair under
`assets/shaders/`. CMake detects DXC and compiles each shader to both DXIL
(Direct3D 12) and SPIR-V (Vulkan). The Windows Actions workflow downloads the
DXC Windows release before configuring the project, so shader compilation is
part of CI rather than an undocumented local prerequisite.

When DXC is not installed locally, the software-projected renderer still builds;
the optional GPU triangle test reports missing shader assets and falls back.
The dedicated launch argument is `--gpu-triangle-test`. It is an opt-in
diagnostic path, not yet the game's default renderer.

The first pipeline uses `SV_VertexID` to generate three colored vertices
without a vertex buffer. It binds a depth-enabled SDL GPU graphics pipeline and
draws three vertices into the swapchain render pass. This isolates shader
loading, backend format selection, pipeline creation, depth testing, and draw
submission before introducing scene meshes.

## Depth buffer

The depth attachment is a GPU texture created with `SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET`. Its dimensions must track the swapchain pixel dimensions. Recreate it on resize, after ensuring prior GPU work no longer references the old resource. The render pass clears depth at the start of each frame and uses a depth-enabled graphics pipeline for geometry.

## Compatibility and performance

- Do not assume every target GPU supports every backend. Probe device creation and report a clear error.
- The current target laptop's exact GPU is not yet confirmed, so no performance or backend compatibility claim is made.
- Keep initial render targets at the window's native pixel size; add scalable render resolution later if profiling shows it is needed.
- Avoid per-frame GPU resource creation. Reuse buffers, textures, and pipelines.
- Keep the software-projected renderer as a fallback until the GPU path passes CI compilation and a runtime smoke test on actual hardware.

## Immediate implementation sequence

1. Add a renderer-backend boundary without changing visible behavior.
2. Add GPU device/window lifecycle in an isolated implementation.
3. Add swapchain clear and a resize-aware depth attachment.
4. Add a minimal triangle pipeline with packaged shader binaries.
5. Port scene meshes and camera transforms.
6. Add materials, texture loading, and lighting after depth-tested geometry is stable.

## Indexed mesh path

The renderer now has a separate indexed-mesh pipeline alongside the original
vertex-ID triangle diagnostic:

- `GpuDeviceContext::uploadMesh` validates 32-bit triangle indices and
  buffer-size limits, creates device-local vertex/index buffers, maps upload
  transfer buffers, copies the data through an SDL GPU copy pass, submits it,
  and waits for the upload to finish before retiring staging resources.
- The mesh pipeline describes the interleaved `GltfVertex` layout
  (POSITION, NORMAL, TEXCOORD_0) and binds a vertex buffer plus a 32-bit index
  buffer before `SDL_DrawGPUIndexedPrimitives`.
- `--gpu-mesh-test` uploads a small synthetic indexed triangle to
  exercise the complete upload/bind/draw path. It is a diagnostic, not yet a
  glTF city-model viewer.
- The regular launch still uses the software scene. Arbitrary glTF model
  transforms, camera matrices, material/texture binding, scene integration,
  and physical-GPU runtime validation remain outstanding.

The mesh path compiled successfully in Windows CI run 51591382329, including DXC shader compilation and CTest. This is compile/test verification only; the diagnostic still needs a physical-GPU runtime smoke test. The mesh path uses the SDL 3.2.10 API contract recorded above. Keep transfer
buffers alive until the copy submission has completed; do not create or upload
mesh buffers every frame. Replace existing mesh resources only after prior
GPU work has been synchronized.

## References

- SDL3 GPU overview: https://wiki.libsdl.org/SDL3/CategoryGPU
- SDL_CreateGPUDevice: https://wiki.libsdl.org/SDL3/SDL_CreateGPUDevice
- SDL_ClaimWindowForGPUDevice: https://wiki.libsdl.org/SDL3/SDL_ClaimWindowForGPUDevice
- SDL_GPUTextureCreateInfo: https://wiki.libsdl.org/SDL3/SDL_GPUTextureCreateInfo
- SDL_GPUDepthStencilTargetInfo: https://wiki.libsdl.org/SDL3/SDL_GPUDepthStencilTargetInfo
- SDL_BeginGPURenderPass: https://wiki.libsdl.org/SDL3/SDL_BeginGPURenderPass

## GPU mesh upload contract (SDL 3.2.10 verified)

The next mesh-rendering slice will use the pinned SDL 3.2.10 buffer API rather
than relying on newer SDL examples:

- Create a device-local vertex buffer with
  `SDL_GPUBufferCreateInfo{ usage = SDL_GPU_BUFFERUSAGE_VERTEX, size = ... }`
  and a separate index buffer with `SDL_GPU_BUFFERUSAGE_INDEX`.
- Create upload staging buffers with
  `SDL_GPUTransferBufferCreateInfo{ usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, size = ... }`.
- Fill staging memory with `SDL_MapGPUTransferBuffer(device, transfer, cycle)`,
  then call `SDL_UnmapGPUTransferBuffer`.
- Record transfers inside `SDL_BeginGPUCopyPass` /
  `SDL_EndGPUCopyPass`, using `SDL_UploadToGPUBuffer` with
  `SDL_GPUTransferBufferLocation` and `SDL_GPUBufferRegion`.
- Describe interleaved glTF vertices with
  `SDL_GPUVertexBufferDescription` (slot, pitch, input_rate,
  instance_step_rate=0) and `SDL_GPUVertexAttribute` (location,
  buffer_slot, format, offset) in `SDL_GPUVertexInputState`.
- Bind buffers with `SDL_BindGPUVertexBuffers` and
  `SDL_BindGPUIndexBuffer`, then issue
  `SDL_DrawGPUIndexedPrimitives`.

The declarations above were checked against the repository's exact SDL
`release-3.2.10` header. This is API research only: the project does not yet
create mesh buffers or issue indexed mesh draws. Resource ownership,
staging-buffer lifetime, vertex shader inputs, and a runtime GPU smoke test
remain implementation work.


## glTF geometry diagnostic

The application accepts `--gpu-model-test <path-to-file.gltf>` as an opt-in
diagnostic. It loads triangle geometry through `GltfAssetLoader`, computes
the mesh bounds, recenters and scales positions into the current diagnostic
clip-space view, then sends the resulting vertex/index arrays through
`GpuDeviceContext::uploadMesh` and indexed drawing.

This confirms that the CPU glTF geometry loader is connected to the GPU mesh
upload/draw path at build and test level. It is not yet a general glTF scene
renderer: node hierarchy and node transforms, cameras, materials, textures,
multiple scene instances, and the regular world renderer are not integrated.
The normal application launch remains on the software-projected fallback.
Windows CI build and CTest passed in run 51592151605. Physical GPU runtime
validation is still outstanding.


## Perspective projection in the glTF diagnostic

The `--gpu-model-test` path now supplies a row-major model-view-projection
matrix through the vertex uniform slot. The diagnostic matrix uses a
right-handed, Y-up camera looking down -Z, a perspective vertical field of
view, near/far clipping planes, and the current window aspect ratio. The
vertex shader declares the matrix as `row_major` to make the CPU/shader
layout explicit.

This is still a diagnostic camera, not the gameplay camera system. glTF node
and scene transforms, camera entities imported from glTF, material/texture
binding, and rendering into the regular city scene remain outstanding.
Windows CI build and CTest passed in run 51593752188:
https://github.com/da09ni09l-dot/SUMY-LIFE/actions/runs/51593752188


## glTF material metadata foundation

The CPU scene loader now preserves a material range for each glTF triangle
primitive (firstIndex, indexCount, and materialIndex) instead of losing
the primitive-to-material relationship when geometry is combined. It also
copies the glTF metallic-roughness material's base-color factor, metallic
factor, roughness factor, and the source image index referenced by the
base-color texture into GltfSceneData.

A regression fixture checks the material factors and primitive range mapping.
This is metadata extraction only: image bytes are not decoded, GPU textures
are not created or bound, and the mesh shader still does not implement PBR
lighting. The regular game renderer remains on its software fallback. The
new code and test are committed; CI verification is pending.


## glTF encoded image payloads

The CPU loader now extracts image payload bytes from the three common glTF storage forms: base64 data URIs, external files resolved relative to the glTF document, and bufferView-backed images. The scene data retains MIME type, source URI (when present), and encoded bytes; PBR materials continue to reference the corresponding scene image index. The automated fixture currently verifies a base64-embedded image and its material link. This does not yet decode PNG/JPEG/WebP pixels, upload an SDL GPU texture, bind a sampler, or sample a texture in the shader. Non-base64 data URIs are explicitly rejected for now. External image files and bufferView payloads are implemented but need dedicated regression fixtures.


## GPU base-color texture and material binding

The scene renderer now maps the CPU loader's primitive material ranges to indexed GPU draws. Each primitive receives its base-color factor through fragment uniform slot 0. If the material references an image, the corresponding scene texture is bound with the shared linear/repeat sampler at fragment sampler slot 0; otherwise the shader multiplies by a 1x1 white fallback texture. The mesh vertex shader passes TEXCOORD_0 to the fragment shader, which samples the base-color map and applies a small directional diffuse term.

SDL's HLSL binding convention for this path is `t0/s0, space2` for the fragment texture/sampler and `b0, space3` for fragment uniform data. The fragment shader declares one sampler and one uniform buffer in its SDL shader metadata. A separate fallback texture/sampler is created at GPU-device initialization so both glTF scenes without images and the standalone indexed-mesh diagnostic have a valid binding.

Limitations: this is base-color sampling with simple diffuse lighting, not full metallic-roughness PBR. Alpha blending/masking, normal maps, metallic/roughness evaluation, emissive/occlusion maps, texture transforms, mipmaps, and GPU runtime verification remain future work.


## Instance normal transforms

GPU scene draws now upload both the model-view-projection matrix and an inverse-transpose normal matrix for each glTF instance. The vertex shader applies the normal matrix before passing normals to fragment lighting. This is required when node transforms contain non-uniform scale; applying the position matrix directly to normals would produce incorrect lighting. The standalone mesh diagnostic supplies an identity normal matrix. Singular transforms are rejected instead of producing undefined lighting.


## Balanced material-lighting pass (2026-12-30)

The mesh fragment shader now uses the glTF metallic and roughness factors in a more structured low-cost lighting approximation. It evaluates a GGX-inspired normal distribution, Schlick Fresnel, and a compact geometry term, then combines energy-reduced diffuse and specular contributions. A hemispheric ambient fill keeps surfaces readable when their normals face away from the key light. This is intended as an incremental quality improvement for the balanced 8 GB RAM target, not a claim of full glTF-conformant PBR.

Commit: 82bbee5a6d70e38f53b1145604f7f2799ba0e29e. CI verification is not yet confirmed. The normal application still uses the software renderer by default, and the GPU scene path still requires physical-device visual testing.


## glTF tangent-space normal maps (2026-12-30)

Material loading retains the glTF `normalTexture` image index and scale. Normal images are marked as linear data and uploaded as `R8G8B8A8_UNORM`; base-color images continue to use sRGB format when supported. The GPU mesh pipeline declares a second fragment sampler and binds base-color and normal textures independently. The vertex stage forwards world-space position, and the fragment stage derives tangent/bitangent directions from screen-space derivatives of world position and UV coordinates, then transforms the sampled tangent-space normal before the existing lighting calculation. This derivative-based frame avoids requiring a glTF TANGENT vertex attribute for the initial path.

The loader and upload validation reject an image assigned to both base-color and normal-map slots because those uses need distinct color-space interpretations. glTF texture transforms and non-default texture-coordinate sets are not implemented yet. Regression coverage checks normal texture reference, scale, linear-data classification, and conflicting image-role rejection. Windows CI and physical GPU appearance still require verification.
