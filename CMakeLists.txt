cmake_minimum_required(VERSION 3.15)
project(Raytracer VERSION 1.0 LANGUAGES CXX CUDA)

set(CMAKE_CUDA_ARCHITECTURES native)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD 20)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_SEPARATE_COMPILATION ON)

option(BUILD_TESTING "Build and register Raytracer tests" OFF)
include(CTest)

find_package(glfw3 3.3.10 REQUIRED)
find_package(CUDAToolkit REQUIRED)

include(FetchContent)

if(BUILD_TESTING)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
    )
    FetchContent_MakeAvailable(googletest)
endif()

FetchContent_Declare(
    fastgltf
    GIT_REPOSITORY https://github.com/spnda/fastgltf.git
    GIT_TAG v1.0.1
)
FetchContent_MakeAvailable(fastgltf)

FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(glm)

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

set(RAYTRACER_CORE_SOURCES
    "${SCRIPTSDIR}/Scenes/Instances/BVHTestScene.cpp"
    "${SCRIPTSDIR}/Scenes/Instances/BunnyMirrorScene.cpp"
    "${SCRIPTSDIR}/Scenes/Instances/BallMoveScene.cpp"
    "${SCRIPTSDIR}/Scenes/SceneUtil/CornellBox.cpp"
    "${SCRIPTSDIR}/Scenes/Instances/BunnyRotateScene.cpp"
    "${SCRIPTSDIR}/Scenes/Instances/CornellBoxTestScene.cpp"
    "${SCRIPTSDIR}/Scenes/Instances/ModelCornellBoxScene.cpp"
    "${SCRIPTSDIR}/Scenes/Instances/StandaloneModelScene.cpp"
    "${SCRIPTSDIR}/Scenes/Instances/LiminalJumpScareScene.cpp"
    "${SCRIPTSDIR}/Scenes/Instances/InterrogationRoomScene.cpp"
    "${SCRIPTSDIR}/Scenes/SceneUtil/Box.cpp"
    "${SCRIPTSDIR}/Scenes/SceneUtil/SceneCostEstimator.cpp"

    "${CAMERA_RAYS_DIR}/Camera.cu"
    "${CAMERA_RAYS_DIR}/DebugNormalsRender.cu"
    "${CAMERA_RAYS_DIR}/PBRRender.cu"
    "${CAMERA_RAYS_DIR}/RenderModes.cpp"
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
    "${MISC_DIR}/CPUTimer.cpp"
    "${MISC_DIR}/GPUTimer.cu"

    "${READERS_SRC_DIR}/ObjReader.cpp"
    "${READERS_SRC_DIR}/GltfReader.cpp"
    "${READERS_SRC_DIR}/ModelReader.cpp"
    "${MATERIALS_DIR}/UVSampler.cpp"

    "${SCENES_DIR}/SceneLoader.cpp"
)

add_library(RaytracerCore STATIC ${RAYTRACER_CORE_SOURCES})
set_target_properties(RaytracerCore PROPERTIES
    CUDA_SEPARABLE_COMPILATION ON
)

target_include_directories(RaytracerCore PUBLIC
    "${HEADERS_DIR}/Camera"
    "${HEADERS_DIR}/Hittables"
    "${HEADERS_DIR}/Materials"
    "${HEADERS_DIR}/RayHits"
    "${HEADERS_DIR}/Util"
)
target_include_directories(RaytracerCore PRIVATE "${stb_SOURCE_DIR}")

target_compile_options(RaytracerCore PRIVATE
    $<$<COMPILE_LANGUAGE:CUDA>:--relocatable-device-code=true --expt-relaxed-constexpr>
    $<$<AND:$<COMPILE_LANGUAGE:CUDA>,$<CONFIG:Debug>>:-G>
    -g
)
target_link_libraries(RaytracerCore PUBLIC CUDA::cudart fastgltf::fastgltf glm::glm)

if(BUILD_TESTING)
    add_library(RaytracerCudaTestHelper STATIC
        "${CMAKE_CURRENT_SOURCE_DIR}/Testing/Correctness/cuda/CudaTestHelper.cu"
    )
    target_link_libraries(RaytracerCudaTestHelper PUBLIC RaytracerCore CUDA::cudart)
    set_target_properties(RaytracerCudaTestHelper PROPERTIES
        CUDA_SEPARABLE_COMPILATION ON
    )

    include(GoogleTest)

    add_executable(RaytracerHostCorrectnessTests
        "${CMAKE_CURRENT_SOURCE_DIR}/Testing/Correctness/host/AabbBoundsTests.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Testing/Correctness/host/TransformTests.cpp"
    )
    target_link_libraries(RaytracerHostCorrectnessTests
        PRIVATE GTest::gtest_main RaytracerCore
    )
    gtest_discover_tests(RaytracerHostCorrectnessTests
        PROPERTIES LABELS "correctness;host"
    )

    add_executable(RaytracerCudaCorrectnessTests
        "${CMAKE_CURRENT_SOURCE_DIR}/Testing/Correctness/cuda/GeometryAndBvhTests.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Testing/Correctness/cuda/SphereIntersectionTests.cpp"
    )
    target_link_libraries(RaytracerCudaCorrectnessTests
        PRIVATE GTest::gtest_main RaytracerCudaTestHelper
    )
    gtest_discover_tests(RaytracerCudaCorrectnessTests
        PROPERTIES LABELS "correctness;cuda"
    )
endif()

add_executable(Raytracer
    "${SCRIPTSDIR}/Main.cpp"
    "${MISC_DIR}/Window.cpp"
    "${MISC_DIR}/PpmWriter.cpp"
)
target_link_libraries(Raytracer PRIVATE RaytracerCore glfw)
set_target_properties(Raytracer PROPERTIES
    CUDA_SEPARABLE_COMPILATION ON
    CUDA_RESOLVE_DEVICE_SYMBOLS ON
    LINKER_LANGUAGE CUDA
)

add_executable(SceneEstimator "${SCRIPTSDIR}/EstimatorMain.cpp")
target_link_libraries(SceneEstimator PRIVATE RaytracerCore)
set_target_properties(SceneEstimator PROPERTIES
    CUDA_SEPARABLE_COMPILATION ON
    CUDA_RESOLVE_DEVICE_SYMBOLS ON
    LINKER_LANGUAGE CUDA
)
