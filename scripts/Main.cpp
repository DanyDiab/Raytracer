#include "headers/Util/PpmWriter.hpp"
#include "headers/Util/Window.hpp"
#include "headers/Camera/RenderFlags.hpp"

#include "headers/Scenes/SceneLoader.hpp"

#include <filesystem>
#include <iomanip>
#include <glm/ext/vector_float3.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>
#include <iostream>
#include <memory>
#include <sstream>
#include <vector>

constexpr int numFrames = 100;
constexpr int framesPerSecond = 30;

const std::string frameDir = "./Frames/Sponza/";

void renderFrames(int argc, char** argv){
    int renderingFlags = Flags::ProcessFlags(argc, argv);

    Scenes::SceneList sceneToLoad = Scenes::SceneList::MODELCORNELLBOX;
    Scenes::SceneInfo sceneInfo = Scenes::LoadScene(sceneToLoad);

    for(int i = 0; i < numFrames; i++){
        sceneInfo.camera.Update();
        
        std::vector<glm::vec3> colors = sceneInfo.camera.Render(sceneInfo, renderingFlags);
        for (glm::vec3& color : colors) {
            color *= sceneInfo.exposure;
        }

        std::ostringstream frameFileName;
        frameFileName << frameDir << std::setw(3) << std::setfill('0') << i << ".ppm";
        FileOps::writeColorsToPPM(
            colors, sceneInfo.viewport.height, sceneInfo.viewport.width, frameFileName.str()
        );

        // Scenes::advanceSceneFrame(sceneToLoad, sceneInfo, 1.0f / framesPerSecond);
    }
}


int main(int argc, char** argv){
    Window window;
    if(!window.createWindow()){
        std::cerr << "Something went wrong while making the window\n";
    }

    std::filesystem::create_directories(frameDir);

    renderFrames(argc, argv);

    window.destroyWindow();

    return 0;
}
