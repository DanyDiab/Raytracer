#include "headers/Util/PpmWriter.hpp"
#include "headers/Util/Window.hpp"
#include "headers/Camera/RenderFlags.hpp"

#include "headers/Scenes/SceneLoader.hpp"
#include "headers/Vulkan/Vulkan.hpp"
#include "headers/Interop/CudaInterop.hpp"

#include <glm/ext/vector_float3.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>
#include <iostream>
#include <memory>
#include <vector>



int main(int argc, char** argv){
    Scenes::SceneList sceneToLoad = Scenes::SceneList::CORNELLBOXTEST;

    Scenes::SceneInfo sceneInfo = Scenes::LoadScene(sceneToLoad);

    int renderingFlags = Flags::ProcessFlags(argc, argv);

    // std::vector<glm::vec3> colors = sceneInfo.camera.Render(sceneInfo.shapeList, renderingFlags);

    // FileOps::writeColorsToPPM(colors, sceneInfo.viewport.height, sceneInfo.viewport.width, "./img.ppm");

    Vulkan vk(
        static_cast<std::uint32_t>(sceneInfo.viewport.width),
        static_cast<std::uint32_t>(sceneInfo.viewport.height)
    );

    CudaInterop cuda;
    CudaHandoffInfo handoffInfo = vk.handoffToCuda();
    cuda.init(handoffInfo);
    sceneInfo.camera.RenderToBuffer(
        sceneInfo,
        renderingFlags,
        cuda.pixelBuffer(),
        handoffInfo.swapRedBlue
    );
    cuda.signalReady();

    vk.run();
}
