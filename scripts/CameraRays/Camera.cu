#include <cuda_device_runtime_api.h>
#include <cuda_runtime.h>

#include "../headers/Hittables/Hittable.cuh"
#include "../headers/Hittables/BVH.cuh"

#include "../headers/Util/GPUMemory.hpp"
#include "../headers/Util/PRNG.cuh"
#include "../headers/Util/Transform.hpp"
#include "../headers/Util/PrintHelper.cuh"
#include "../headers/Util/GPUTimer.cuh"
#include "../headers/Util/ProgressBar.cuh"
#include "../headers/Util/KeyboardInputReader.hpp""

#include "../headers/RayHits/Ray.cuh"
#include "../headers/RayHits/HitRecord.hpp"

#include "../headers/Camera/RenderFlags.hpp"
#include "../headers/Camera/CameraRayGenerationInfo.hpp"
#include "../headers/Camera/RenderModes/PBRRender.cuh"
#include "../headers/Camera/PPFX/PostProcessing.cuh"
#include "../headers/Camera/Camera.hpp"

#include "../headers/Camera/RenderModes/RenderModes.hpp"
#include "../headers/Camera/RenderModes/DebugNormalsRender.cuh"
#include "../headers/Camera/RenderModes/DebugHeatmap.cuh"

#include "../headers/Scenes/SceneInfo.hpp"

#include <cstdint>
#include <cuda_runtime.h>
#include <driver_types.h>
#include <glm/common.hpp>
#include <glm/ext/quaternion_common.hpp>
#include <glm/ext/quaternion_geometric.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/vec3.hpp>
#include <glm/gtc/quaternion.hpp>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <vector>
#include <chrono>
#include <stdexcept>
#include <device_launch_parameters.h>
#include <cuda/std/cmath>

void Camera::registerCamKeysWithInput(){
    for(const auto& key : GLFWCamMoveKeys){
        Input::registerKeyIntoMap(key);
    }
}

Camera::Camera(ViewportInfo vi, CamInfo camInfo) {
    transform = {
        .position = glm::vec3(0,0,0),
        .rotation = glm::quat(1,0,0,0),
        .scale = glm::vec3(1,1,1)
    };

    this->viewportInfo = vi;
    this->camInfo = camInfo;
}

Camera::Camera(ViewportInfo vi, CamInfo camInfo, glm::vec3 pos, glm::quat rot){
    transform = {
        .position = pos,
        .rotation = rot,
        .scale = glm::vec3(1,1,1)
    };

    this->viewportInfo = vi;
    this->camInfo = camInfo;
}

CameraRayGenerationInfo Camera::GetRayGenerationInfo() const {
    const int width = viewportInfo.width;
    const int height = viewportInfo.height;
    return CameraRayGenerationInfo{
        .forward = transform.forward(),
        .right = transform.right(),
        .up = transform.up(),
        .camPos = transform.position,
        .leftOffset = transform.position.x - (width / 2.0f),
        .botOffset = transform.position.y - (height / 2.0f),
        .width = width,
        .height = height,
        .useJitter = true,
        .camInfo = camInfo
    };
}

__global__ void RenderPass(
    int numRays,
    glm::vec3* colors,
    CameraRayGenerationInfo camInfo,
    double currTime,
    curandState_t* prngStates,
    glm::vec3 skyColor,
    RenderOptions::RenderMode mode,
    BVH::BVHNode* nodes,
    Raytracer::Hittable* primitives,
    Raytracer::Material* MaterialTable,
    cudaTextureObject_t* textures
){
    int index = threadIdx.x + (blockDim.x * blockIdx.x);

    if(index < numRays){
        curandState_t prngState = prngStates[index];
        Raytracer::Ray ray = Raytracer::generateRayWithDeviation(camInfo,currTime,index, &prngState);

        glm::vec3 color;
        switch(mode){
            case RenderOptions::RenderMode::D_NORMALS:
                color = DebugNormalsShade(
                    ray,
                    nodes,
                    primitives,
                    MaterialTable,
                    skyColor
                );

                break;
            case RenderOptions::RenderMode::PBR:
                color = PBRShade(
                    ray,
                    &prngState,
                    nodes,
                    primitives,
                    MaterialTable,
                    textures,
                    skyColor,
                    camInfo.camInfo.quality.maxNumBounces
                );

                break;
            case RenderOptions::RenderMode::D_HEATMAP:
                color = DebugHeatMapShade(
                    ray,
                    &prngState,
                    nodes,
                    primitives,
                    MaterialTable,
                    camInfo.camInfo.quality.maxNumBounces
                );

                break;
            default:
                color = skyColor;
                break;
        }

        colors[index] += color;

        prngStates[index] = prngState;
    }
}

__device__ std::uint8_t ToLinearUnorm8(float value){
    value = fminf(fmaxf(value, 0.0f), 1.0f);
    return static_cast<std::uint8_t>(value * 255.0f + 0.5f);
}

__global__ void PackLinearRgbToRgba8(
    const glm::vec3* colors,
    glm::u8vec4* outputPixels,
    int numPixels,
    bool swapRedBlue
){
    const int index = threadIdx.x + blockDim.x * blockIdx.x;
    if(index >= numPixels){
        return;
    }

    const glm::vec3 color = colors[index];
    const std::uint8_t r = ToLinearUnorm8(color.r);
    const std::uint8_t g = ToLinearUnorm8(color.g);
    const std::uint8_t b = ToLinearUnorm8(color.b);
    outputPixels[index] = swapRedBlue
        ? glm::u8vec4(b, g, r, 255)
        : glm::u8vec4(r, g, b, 255);
}

void UploadTextureHandleTable(
    GPUMemory& memory,
    const std::vector<cudaTextureObject_t>& textureHandles
) {
    if (textureHandles.empty()) {
        return;
    }

    const std::size_t tableBytes =
        textureHandles.size() * sizeof(cudaTextureObject_t);
    cudaError_t cudaStatus = cudaMalloc(&memory.textures, tableBytes);
    if (cudaStatus != cudaSuccess) {
        std::cerr << "Could not allocate the CUDA texture table: "
                  << cudaGetErrorString(cudaStatus) << '\n';
        return;
    }

    cudaStatus = cudaMemcpy(
        memory.textures,
        textureHandles.data(),
        tableBytes,
        cudaMemcpyHostToDevice
    );
    if (cudaStatus == cudaSuccess) {
        return;
    }

    std::cerr << "Could not upload the CUDA texture table: "
              << cudaGetErrorString(cudaStatus) << '\n';
    cudaFree(memory.textures);
    memory.textures = nullptr;
}

GPUMemory initGPUMemory(
    int width,
    int height,
    BVH::BVH bvh,
    const Scenes::ScenePrimitives& scenePrimitives,
    std::optional<unsigned long long> seed = std::nullopt
) {
    int numPixels = height * width;

    glm::vec3* colors;
    int colorBytes = numPixels * sizeof(glm::vec3);

    cudaMalloc(&colors,colorBytes);
    cudaMemset(colors, 0, colorBytes);
    int numNodes = bvh.nodes.size();
    BVH::BVHNode* nodes;

    cudaMalloc(&nodes, numNodes * sizeof(BVH::BVHNode));
    cudaMemcpy(nodes, bvh.nodes.data(), numNodes * sizeof(BVH::BVHNode), cudaMemcpyHostToDevice);

    int numPrimitives = bvh.primitives.size();
    Raytracer::Hittable* primitives;
    cudaMalloc(&primitives, numPrimitives * sizeof(Raytracer::Hittable));
    cudaMemcpy(primitives, bvh.primitives.data(), numPrimitives * sizeof(Raytracer::Hittable), cudaMemcpyHostToDevice);

    int numMaterials = scenePrimitives.materialTable.size();
    Raytracer::Material* gpuMatTable;

    size_t matSize = numMaterials * sizeof(Raytracer::Material);
    cudaMalloc(&gpuMatTable, matSize);
    cudaMemcpy(
        gpuMatTable,
        scenePrimitives.materialTable.data(),
        matSize,
        cudaMemcpyHostToDevice
    );

    GPUMemory memory{};
    std::vector<cudaTextureObject_t> textureHandles(
        scenePrimitives.textureTable.size(),
        0
    );
    const cudaChannelFormatDesc channelDesc = cudaCreateChannelDesc<uchar4>();
    for (std::size_t textureIndex = 0;
         textureIndex < scenePrimitives.textureTable.size();
         ++textureIndex) {
        const Raytracer::Texture& texture = scenePrimitives.textureTable[textureIndex];
        if (texture.imageIndex < 0 || static_cast<std::size_t>(texture.imageIndex) >= scenePrimitives.imageTable.size()) {
            continue;
        }

        const Raytracer::TextureImage& image =
            scenePrimitives.imageTable[static_cast<std::size_t>(texture.imageIndex)];
        if (image.width <= 0 || image.height <= 0) {
            continue;
        }

        const std::size_t rowBytes = static_cast<std::size_t>(image.width) * 4;
        if (static_cast<std::size_t>(image.height)
                > std::numeric_limits<std::size_t>::max() / rowBytes
            || image.rgba.size() < rowBytes * static_cast<std::size_t>(image.height)) {
            std::cerr << "Skipping invalid image for texture " << textureIndex << ".\n";
            continue;
        }

        cudaArray_t imageArray = nullptr;
        cudaError_t cudaStatus = cudaMallocArray(
            &imageArray,
            &channelDesc,
            static_cast<std::size_t>(image.width),
            static_cast<std::size_t>(image.height)
        );
        if (cudaStatus != cudaSuccess) {
            std::cerr << "Could not allocate CUDA image for texture " << textureIndex
                      << ": " << cudaGetErrorString(cudaStatus) << '\n';
            continue;
        }

        cudaStatus = cudaMemcpy2DToArray(
            imageArray,
            0,
            0,
            image.rgba.data(),
            rowBytes,
            rowBytes,
            static_cast<std::size_t>(image.height),
            cudaMemcpyHostToDevice
        );
        if (cudaStatus != cudaSuccess) {
            std::cerr << "Could not upload image for texture " << textureIndex
                      << ": " << cudaGetErrorString(cudaStatus) << '\n';
            cudaFreeArray(imageArray);
            continue;
        }

        cudaResourceDesc resourceDesc{};
        resourceDesc.resType = cudaResourceTypeArray;
        resourceDesc.res.array.array = imageArray;

        cudaTextureDesc textureDesc{};
        textureDesc.addressMode[0] = cudaAddressModeWrap;
        textureDesc.addressMode[1] = cudaAddressModeWrap;
        textureDesc.filterMode = cudaFilterModeLinear;
        textureDesc.readMode = cudaReadModeNormalizedFloat;
        textureDesc.normalizedCoords = 1;

        cudaTextureObject_t textureObject = 0;
        cudaStatus = cudaCreateTextureObject(
            &textureObject,
            &resourceDesc,
            &textureDesc,
            nullptr
        );
        if (cudaStatus != cudaSuccess) {
            std::cerr << "Could not create CUDA texture object " << textureIndex
                      << ": " << cudaGetErrorString(cudaStatus) << '\n';
            cudaFreeArray(imageArray);
            continue;
        }

        textureHandles[textureIndex] = textureObject;
        memory.hostMemory.textureArrays.push_back(imageArray);
        memory.hostMemory.textureObjects.push_back(textureObject);
    }

    UploadTextureHandleTable(memory, textureHandles);


    curandState_t* prngStates;

    int stateBytes = sizeof(curandState_t) * numPixels;

    cudaMalloc(&prngStates, stateBytes);
    cudaMemset(prngStates, 0, stateBytes);

    auto now = std::chrono::system_clock::now();
    auto epoch = now.time_since_epoch();
    unsigned long long seedToSet = seed.has_value() ?
        seed.value() :
        std::chrono::duration_cast<std::chrono::nanoseconds>(epoch).count();

    int threads = 256;
    int blocks = (numPixels + threads - 1) / threads;


    PRNG::initRandStates<<<blocks, threads>>>(seedToSet, prngStates, numPixels);

    memory.colors = colors;
    memory.prngStates = prngStates;
    memory.nodes = nodes;
    memory.primitives = primitives;
    memory.materialTable = gpuMatTable;

    return memory;
}

void releaseGPUMemory(GPUMemory& memory) {
    if (memory.textures != nullptr) cudaFree(memory.textures);
    if (memory.materialTable != nullptr) cudaFree(memory.materialTable);
    if (memory.primitives != nullptr) cudaFree(memory.primitives);
    if (memory.nodes != nullptr) cudaFree(memory.nodes);
    if (memory.colors != nullptr) cudaFree(memory.colors);
    if (memory.prngStates != nullptr) cudaFree(memory.prngStates);

    for (cudaTextureObject_t textureObject : memory.hostMemory.textureObjects) {
        cudaDestroyTextureObject(textureObject);
    }
    for (cudaArray_t textureArray : memory.hostMemory.textureArrays) {
        cudaFreeArray(textureArray);
    }
}

void launchRenderPass(
    GPUMemory memory,
    int numRays,
    CameraRayGenerationInfo camInfo,
    double currTime,
    glm::vec3 skyColor,
    RenderOptions::RenderMode mode,
    cudaStream_t stream
) {
    int threads = 256;
    int blocks = (numRays + threads - 1) / threads;

    RenderPass<<<blocks, threads, 0, stream>>>(
        numRays,
        memory.colors,
        camInfo,
        currTime,
        memory.prngStates,
        skyColor,
        mode,
        memory.nodes,
        memory.primitives,
        memory.materialTable,
        memory.textures
    );
}

std::vector<glm::vec3> Camera::Render(
    Scenes::SceneInfo& sceneInfo,
    int flags,
    std::optional<unsigned long long> seed
){
    return RenderImpl(sceneInfo, flags, seed, nullptr, false);
}

void Camera::RenderToBuffer(
    Scenes::SceneInfo& sceneInfo,
    int flags,
    glm::u8vec4* outputPixels,
    bool swapRedBlue,
    std::optional<unsigned long long> seed
){
    if(outputPixels == nullptr){
        throw std::invalid_argument("RenderToBuffer requires a CUDA pixel buffer");
    }
    RenderImpl(sceneInfo, flags, seed, outputPixels, swapRedBlue);
}

std::vector<glm::vec3> Camera::RenderImpl(
    Scenes::SceneInfo& sceneInfo,
    int flags,
    std::optional<unsigned long long> seed,
    glm::u8vec4* outputPixels,
    bool swapRedBlue
){
    bool timerEnabled = flags & Flags::bitFor("-perf");

    RenderOptions::RenderMode renderingMode = RenderOptions::GetRenderMode(flags);

    cudaStream_t stream;

    cudaStreamCreate(&stream);
    Time::GPUTimer timer(timerEnabled, stream);
    // glm::vec3 skyColor = glm::vec3(155 / 255.0,203 / 255.0,242 / 255.0);
    glm::vec3 skyColor = glm::vec3(.2f);

    int width = viewportInfo.width;
    int height = viewportInfo.height;
    int numRays = width * height;

    float left = transform.position.x - (width / 2.0f);
    float bot = transform.position.y - (height / 2.0f);

    BVH::BVH bvh = BVH::BVH(sceneInfo.primitives.shapeList);

    timer.addMarker("INIT GPU MEMORY");
    GPUMemory GPUmemory = initGPUMemory(width, height, bvh, sceneInfo.primitives, seed);
    timer.addMarker("INIT GPU MEMORY");
    CameraRayGenerationInfo camInfo;

    camInfo.botOffset = bot;
    camInfo.leftOffset = left;
    camInfo.camPos = transform.position;
    camInfo.forward = transform.forward();
    camInfo.right = transform.right();
    camInfo.up = transform.up();
    camInfo.width = width;
    camInfo.height = height;


    camInfo.camInfo = sceneInfo.camera.camInfo;

    int samples = sceneInfo.camera.camInfo.quality.SamplesPerPixel;

    std::vector<progressInfo> progressData;
    const auto renderStartTime = std::chrono::steady_clock::now();
    if (flags & Flags::bitFor("-pro")) {
        progressData.resize(samples);
    }

    timer.addMarker("Render Pass");
    for(int i = 0; i < samples; i++){
        auto now = std::chrono::system_clock::now();
        auto epoch = now.time_since_epoch();
        double currTime = std::chrono::duration_cast<std::chrono::nanoseconds>(epoch).count();

        launchRenderPass(GPUmemory, numRays, camInfo, currTime, skyColor, renderingMode, stream);

        if(flags & Flags::bitFor("-pro")){
            progressData[i] = {
                .percent = static_cast<float>(i + 1) / static_cast<float>(samples),
                .samplesCompleted = i + 1,
                .totalSamples = samples,
                .startTime = renderStartTime
            };
            cudaLaunchHostFunc(stream, ProgressCallBack, &progressData[i]);
        }

        timer.addMarker("Render Pass");
    }
    timer.addMarker("Post Processing");
    PPFX::ApplyProcessing(GPUmemory.colors, renderingMode, numRays, stream, samples);
    timer.addMarker("Post Processing");

    std::vector<glm::vec3> colors;
    if(outputPixels != nullptr){
        PackLinearRgbToRgba8<<<(numRays + 255) / 256, 256, 0, stream>>>(
            GPUmemory.colors,
            outputPixels,
            numRays,
            swapRedBlue
        );
        cudaError_t status = cudaGetLastError();
        if(status != cudaSuccess){
            cudaStreamDestroy(stream);
            releaseGPUMemory(GPUmemory);
            throw std::runtime_error(
                std::string("failed to launch RGBA8 packing kernel: ") + cudaGetErrorString(status)
            );
        }
    }
    else{
        colors.resize(numRays);
        timer.addMarker("GPU TO CPU MEMCPY");
        cudaMemcpy(colors.data(), GPUmemory.colors, numRays * sizeof(glm::vec3), cudaMemcpyDeviceToHost);
        timer.addMarker("GPU TO CPU MEMCPY");
    }

    cudaError_t syncStatus = cudaStreamSynchronize(stream);
    if(syncStatus != cudaSuccess){
        cudaStreamDestroy(stream);
        releaseGPUMemory(GPUmemory);
        throw std::runtime_error(
            std::string("failed to finish CUDA camera render: ") + cudaGetErrorString(syncStatus)
        );
    }
    if(timerEnabled){
        timer.printAllGroupTimes();
    }

    cudaStreamDestroy(stream);
    releaseGPUMemory(GPUmemory);

    return colors;
}


void Camera::Update(){
    for(const auto& key : GLFWCamMoveKeys){
        if(Input::Pressed(key)){
            std::cout << "something is pressed";
        }
    }
}