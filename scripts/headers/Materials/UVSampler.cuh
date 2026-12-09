#pragma once

#include <cuda_runtime.h>
#include <glm/ext/vector_float2.hpp>
#include <glm/ext/vector_float3.hpp>


__device__ glm::vec2 sampleUV(glm::vec3 barcycentric, glm::vec2 uv1, glm::vec2 uv2, glm::vec2 uv3);
