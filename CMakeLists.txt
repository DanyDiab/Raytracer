cmake_minimum_required(VERSION 3.15)
if(NOT DEFINED CMAKE_CUDA_HOST_COMPILER)
    set(CMAKE_CUDA_HOST_COMPILER /usr/bin/g++-14)
endif()
project(Raytracer VERSION 1.0 LANGUAGES CXX CUDA)

set(CMAKE_CUDA_ARCHITECTURES native)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_SEPARATE_COMPILATION ON)


find_package(glfw3 3.3.10 REQUIRED)
find_package(CUDAToolkit REQUIRED)

include(FetchContent)
FetchContent_Declare(
    fastgltf
    GIT_REPOSITORY https://github.com/spnda/fastgltf.git
    GIT_TAG v1.0.1
)
FetchContent_MakeAvailable(fastgltf)

FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG 1da9ade1e66195252114f5da497f244704a6c58d
)
FetchContent_MakeAvailable(stb)

set(SCRIPTSDIR "${CMAKE_CURRENT_SOURCE_DIR}/scripts")
set(CAMERA_RAYS_DIR "${SCRIPTSDIR}/CameraRays")
set(HITTABLES_DIR "${SCRIPTSDIR}/Hittables")
set(MISC_DIR "${SCRIPTSDIR}/Misc")
set(SCENES_DIR "${SCRIPTSDIR}/Scenes")
set(HEADERS_DIR "${SCRIPTSDIR}/headers")
set(READERS_SRC_DIR "${SCRIPTSDIR}/Readers")
set(MATERIALS_DIR "${SCRIPTSDIR}/Materials")

set_source_files_properties(
    "${MATERIALS_DIR}/UVSampler.cpp"
    PROPERTIES LANGUAGE CUDA
)

add_executable(Raytracer
    "${SCRIPTSDIR}/Main.cpp"
    "${SCRIPTSDIR}/Scenes/SceneLoader.cpp"
    "${SCRIPTSDIR}/headers/Scenes/SceneInfo.hpp"
    "${HEADERS_DIR}/Scenes/SceneUtil.hpp"
    "${SCRIPTSDIR}/Scenes/BVHTestScene.cpp"
    "${SCRIPTSDIR}/Scenes/BunnyMirrorScene.cpp"
    "${SCRIPTSDIR}/Scenes/BallMoveScene.cpp"
    "${SCRIPTSDIR}/Scenes/SceneUtil/CornellBox.cpp"
    "${SCRIPTSDIR}/Scenes/BunnyRotateScene.cpp"
    "${SCRIPTSDIR}/Scenes/CornellBoxTestScene.cpp"
    "${SCRIPTSDIR}/Scenes/ModelCornellBoxScene.cpp"
    "${SCRIPTSDIR}/Scenes/StandaloneModelScene.cpp"
    "${SCRIPTSDIR}/Scenes/SceneUtil/Box.cpp"

    "${CAMERA_RAYS_DIR}/Camera.cu"
    "${CAMERA_RAYS_DIR}/Ray.cu"
    "${CAMERA_RAYS_DIR}/RayAveraging.cu"

    "${HITTABLES_DIR}/Hittable.cu"
    "${HITTABLES_DIR}/Sphere.cu"
    "${HITTABLES_DIR}/Triangle.cu"
    "${HITTABLES_DIR}/Plane.cu"
    "${HITTABLES_DIR}/Mesh.cpp"
    "${HITTABLES_DIR}/AABB.cu"
    "${HITTABLES_DIR}/BVH.cu"



    "${MISC_DIR}/PRNG.cu"
    "${MISC_DIR}/Window.cpp"
    "${MISC_DIR}/PpmWriter.cpp"
    "${MISC_DIR}/CPUTimer.cpp"
    "${MISC_DIR}/GPUTimer.cu"

    "${READERS_SRC_DIR}/ObjReader.cpp"
    "${READERS_SRC_DIR}/GltfReader.cpp"
    "${READERS_SRC_DIR}/ModelReader.cpp"
    "${MATERIALS_DIR}/UVSampler.cpp"

    "${SCENES_DIR}/BunnyMirrorScene.cpp"
    "${SCENES_DIR}/SceneLoader.cpp"
    "${SCENES_DIR}/BVHTestScene.cpp"
)
set_target_properties(Raytracer PROPERTIES
    CUDA_SEPARATE_COMPILATION ON
    CUDA_RESOLVE_DEVICE_SYMBOLS ON
    LINKER_LANGUAGE CUDA
)


target_include_directories(Raytracer PRIVATE
    "${HEADERS_DIR}/Camera"
    "${HEADERS_DIR}/Hittables"
    "${HEADERS_DIR}/Materials"
    "${HEADERS_DIR}/RayHits"
    "${HEADERS_DIR}/Util"
)
target_include_directories(Raytracer PRIVATE "${stb_SOURCE_DIR}")

target_compile_options(Raytracer PRIVATE $<$<COMPILE_LANGUAGE:CUDA>:--relocatable-device-code=true --expt-relaxed-constexpr>)
target_compile_options(Raytracer PRIVATE $<$<AND:$<COMPILE_LANGUAGE:CUDA>,$<CONFIG:Debug>>:-G>)

target_link_libraries(Raytracer PRIVATE glfw CUDA::cudart fastgltf::fastgltf)

target_compile_options(Raytracer PRIVATE -g)
