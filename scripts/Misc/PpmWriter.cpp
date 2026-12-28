

#include <algorithm>
#include <iostream>
#include <vector>
#include <glm/ext/vector_float3.hpp>
#include <fstream>

#include "../headers/Util/PpmWriter.hpp"

void FileOps::writeColorsToPPM(std::vector<glm::vec3> colors, int height, int width, std::string filePath){

    std::ofstream ppmFile(filePath);

    ppmFile << "P3\n" << width << ' ' << height << "\n255\n";

    for(int i = 0; i < colors.size(); i++){
        glm::vec3 color = colors.at(i);

        int ir = std::clamp(color.r, 0.0f, 1.0f) * 255.9999f;
        int ig = std::clamp(color.g, 0.0f, 1.0f) * 255.9999f;
        int ib = std::clamp(color.b, 0.0f, 1.0f) * 255.9999f;

        ppmFile << ir << ' ' << ig << ' ' << ib << '\n';
    }
    ppmFile << std::flush;
}
