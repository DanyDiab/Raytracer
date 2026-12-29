#pragma once

#include <cuda_runtime_api.h>
#include <glm/ext/vector_uint4_sized.hpp>

#include "CudaHandoffInfo.hpp"

static_assert(sizeof(glm::u8vec4) == 4);

class CudaInterop{
    public:
        CudaInterop() = default;
        ~CudaInterop();

        CudaInterop(const CudaInterop&) = delete;
        CudaInterop& operator=(const CudaInterop&) = delete;

        void init(CudaHandoffInfo& handoffInfo);
        void signalReady();

        glm::u8vec4* pixelBuffer() const { return mPixelBuffer; }
        cudaExternalSemaphore_t readySemaphore() const { return mReadySemaphore; }

    private:
        cudaExternalMemory_t mExternalMemory = nullptr;
        cudaExternalSemaphore_t mReadySemaphore = nullptr;
        glm::u8vec4* mPixelBuffer = nullptr;
        int mCudaDevice = -1;

        int findMatchingCudaDevice(const CudaHandoffInfo& handoffInfo) const;
        void destroyResources();
};
