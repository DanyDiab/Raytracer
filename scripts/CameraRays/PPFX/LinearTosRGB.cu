#include <glm/vec3.hpp>

constexpr float CUTOFF = 0.0031308f;

namespace {


    
    __device__ float convertChannel(float intensity){
        
        float newIntensity = intensity <= CUTOFF 
            ? 12.92 * intensity 
            : 1.055 * pow(intensity, 1.0f/2.4f) - .055f;
       
       return newIntensity; 
    }
    
    __device__ void convertPixel(glm::vec3& pixel){
        pixel.r = convertChannel(pixel.r);
        pixel.g = convertChannel(pixel.g);
        pixel.b = convertChannel(pixel.b);
    }
}