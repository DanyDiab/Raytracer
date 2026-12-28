#pragma once

#include <cuda_runtime_api.h>
#include <glm/vec3.hpp>

#include "CudaHandoffInfo.hpp"

class CudaInterop{
    public:
        CudaInterop() = default;
        ~CudaInterop();

        CudaInterop(const CudaInterop&) = delete;
        CudaInterop& operator=(const CudaInterop&) = delete;

        void init(CudaHandoffInfo& handoffInfo);

        glm::vec3* pixelBuffer() const { return mPixelBuffer; }
        cudaExternalSemaphore_t readySemaphore() const { return mReadySemaphore; }

    private:
        cudaExternalMemory_t mExternalMemory = nullptr;
        cudaExternalSemaphore_t mReadySemaphore = nullptr;
        glm::vec3* mPixelBuffer = nullptr;
        int mCudaDevice = -1;

        int findMatchingCudaDevice(const CudaHandoffInfo& handoffInfo) const;
        void destroyResources();
};
