#include "../headers/Materials/UVSampler.cuh"

__device__ glm::vec2 sampleUV(glm::vec3 barycentric, glm::vec2 uv1, glm::vec2 uv2, glm::vec2 uv3) {
    return uv1 * barycentric.x + uv2 * barycentric.y + uv3 * barycentric.z;
}
