cmake_minimum_required(VERSION 3.27)
project(Raytracer VERSION 1.0 LANGUAGES CXX CUDA)

set(CMAKE_CUDA_ARCHITECTURES native)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD 20)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_SEPARATE_COMPILATION ON)

option(BUILD_TESTING "Build and register Raytracer tests" OFF)
include(CTest)

find_package(Vulkan REQUIRED)

include(FetchContent)

find_package(glfw3 3.4 QUIET)
if(NOT glfw3_FOUND)
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
    if(UNIX AND NOT APPLE)
        set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
    endif()

    FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.4
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(glfw)
endif()

if(TARGET glfw)
    set(GLFW_TARGET glfw)
elseif(TARGET glfw3::glfw)
    set(GLFW_TARGET glfw3::glfw)
else()
    message(FATAL_ERROR "GLFW was found but did not provide a usable CMake target")
endif()

find_package(CUDAToolkit REQUIRED)
find_package(glm CONFIG REQUIRED)

if(BUILD_TESTING)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
    )
    FetchContent_MakeAvailable(googletest)
endif()

find_package(nlohmann_json 3.11.3 QUIET)
if(NOT TARGET nlohmann_json::nlohmann_json)
    FetchContent_Declare(
        nlohmann_json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG v3.11.3
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(nlohmann_json)
endif()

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
set(HEADERS_DIR "${SCRIPTSDIR}/headers")

set(CAMERA_RAYS_DIR "${SCRIPTSDIR}/CameraRays")
set(CAMERA_RENDER_MODES_DIR "${CAMERA_RAYS_DIR}/RenderModes")
set(CAMERA_POST_PROCESS_DIR "${CAMERA_RAYS_DIR}/PPFX")

set(MATERIALS_DIR "${SCRIPTSDIR}/Materials")
set(HITTABLES_DIR "${SCRIPTSDIR}/Hittables")

set(MISC_DIR "${SCRIPTSDIR}/Misc")
set(READERS_SRC_DIR "${SCRIPTSDIR}/Readers")

set(SCENES_DIR "${SCRIPTSDIR}/Scenes")
set(SCENE_INSTANCES_DIR "${SCENES_DIR}/Instances")
set(SCENEUTIL_DIR "${SCENES_DIR}/SceneUtil")
set(VULKAN_DIR "${SCRIPTSDIR}/Vulkan")

set(SOURCE_DIRS
    "${SCENE_INSTANCES_DIR}"
    "${SCENEUTIL_DIR}"
    "${CAMERA_RAYS_DIR}"
    "${CAMERA_RENDER_MODES_DIR}"
    "${CAMERA_POST_PROCESS_DIR}"
    "${HITTABLES_DIR}"
    "${MATERIALS_DIR}"
    "${MISC_DIR}"
    "${READERS_SRC_DIR}"
    "${SCENES_DIR}"
)

function(collect_sources OUT_VAR)
    set(result "")
    foreach(dir IN LISTS ARGN)
        file(GLOB files CONFIGURE_DEPENDS "${dir}/*.cpp" "${dir}/*.cu")
        list(APPEND result ${files})
    endforeach()
    set(${OUT_VAR} "${result}" PARENT_SCOPE)
endfunction()

collect_sources(RAYTRACER_CORE_SOURCES ${SOURCE_DIRS})
list(REMOVE_DUPLICATES RAYTRACER_CORE_SOURCES)
list(REMOVE_ITEM RAYTRACER_CORE_SOURCES
    "${MISC_DIR}/Window.cpp"
    "${MISC_DIR}/KeyboardInputReader.cpp"
    "${MISC_DIR}/PpmWriter.cpp"
    "${MISC_DIR}/vulkanTest.cpp"
)

file(GLOB VULKAN_SOURCES CONFIGURE_DEPENDS "${VULKAN_DIR}/*.cpp")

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
target_link_libraries(RaytracerCore PUBLIC CUDA::cudart fastgltf::fastgltf glm::glm "${GLFW_TARGET}")
target_compile_definitions(RaytracerCore PUBLIC GLFW_INCLUDE_NONE)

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

add_executable(PerformanceInfo
    "${CMAKE_CURRENT_SOURCE_DIR}/Testing/Performance/Main.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Testing/Performance/TestRegistry.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Testing/Performance/TestRunner.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Testing/Performance/RunLog.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Testing/Performance/SceneProfiler.cu"
    "${CMAKE_CURRENT_SOURCE_DIR}/Testing/Performance/TestInstances/SponzaRenderTest.cu"
    "${CMAKE_CURRENT_SOURCE_DIR}/Testing/Performance/TestInstances/CornellDragonScene.cu"
    "${CMAKE_CURRENT_SOURCE_DIR}/Testing/Performance/Util/CommandRunner.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Testing/Performance/Util/GitInfo.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Testing/Performance/Util/SystemInfo.cpp"
)

target_include_directories(PerformanceInfo PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/Testing/Performance"
    "${CMAKE_CURRENT_SOURCE_DIR}/Testing/Performance/Util"
    "${HEADERS_DIR}"
)

target_link_libraries(PerformanceInfo PRIVATE RaytracerCore nlohmann_json::nlohmann_json)
target_compile_definitions(PerformanceInfo PRIVATE
    "PERFORMANCE_LOG_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/Testing/Performance/PerformanceLog.jsonl\""
    "PERFORMANCE_BUILD_TYPE=\"${CMAKE_BUILD_TYPE}\""
    "RAYTRACER_MODEL_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/Models\""
)

set_target_properties(PerformanceInfo PROPERTIES
    CUDA_SEPARABLE_COMPILATION ON
    CUDA_RESOLVE_DEVICE_SYMBOLS ON
    LINKER_LANGUAGE CUDA
)

add_executable(Raytracer
    "${SCRIPTSDIR}/Main.cpp"
    "${MISC_DIR}/Window.cpp"
    "${MISC_DIR}/KeyboardInputReader.cpp"
    "${MISC_DIR}/PpmWriter.cpp"
)

if(DEFINED glfw_SOURCE_DIR)
    target_include_directories(Raytracer PRIVATE "${glfw_SOURCE_DIR}/include")
endif()

target_link_libraries(Raytracer PRIVATE RaytracerCore "${GLFW_TARGET}")
set_target_properties(Raytracer PROPERTIES
    CUDA_SEPARABLE_COMPILATION ON
    CUDA_RESOLVE_DEVICE_SYMBOLS ON
    LINKER_LANGUAGE CUDA
)

add_executable(VulkanTriangle
    "${SCRIPTSDIR}/VulkanMain.cpp"
    "${MISC_DIR}/KeyboardInputReader.cpp"
    "${SCRIPTSDIR}/Interop/CudaInterop.cu"
    "${SCRIPTSDIR}/shaders/ShaderLoader.cpp"
    ${VULKAN_SOURCES}
)
if(DEFINED glfw_SOURCE_DIR)
    target_include_directories(VulkanTriangle PRIVATE "${glfw_SOURCE_DIR}/include")
endif()
target_link_libraries(VulkanTriangle PRIVATE RaytracerCore "${GLFW_TARGET}" Vulkan::Vulkan)
set_target_properties(VulkanTriangle PROPERTIES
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
