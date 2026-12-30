#include <cstring>
#include <stdexcept>
#include <string>
#include <unistd.h>
#include <cuda_runtime_api.h>

#if !defined(__linux__)
    #error "CUDA/Vulkan external interop is supported on Linux only"
#endif

#include "../headers/Interop/CudaInterop.hpp"

namespace {

void checkCuda(cudaError_t result, const char* operation){
    if(result != cudaSuccess){
        throw std::runtime_error(
            std::string(operation) + ": " + cudaGetErrorString(result)
        );
    }
}

void closeFd(int& fd){
    if(fd >= 0){
        close(fd);
        fd = -1;
    }
}

}

CudaInterop::~CudaInterop(){
    destroyResources();
}

int CudaInterop::findMatchingCudaDevice(const CudaHandoffInfo& handoffInfo) const{
    int deviceCount = 0;
    checkCuda(cudaGetDeviceCount(&deviceCount), "cudaGetDeviceCount");

    for(int device = 0; device < deviceCount; ++device){
        cudaDeviceProp properties{};
        if(cudaGetDeviceProperties(&properties, device) != cudaSuccess){
            continue;
        }
        if(std::memcmp(
            properties.uuid.bytes,
            handoffInfo.vulkanDeviceUuid.data(),
            handoffInfo.vulkanDeviceUuid.size()
        ) == 0){
            return device;
        }
    }

    throw std::runtime_error("no CUDA device matches the Vulkan device UUID");
}

void CudaInterop::init(CudaHandoffInfo& handoffInfo){
    if(mExternalMemory != nullptr || mReadySemaphore != nullptr || mPixelBuffer != nullptr){
        throw std::runtime_error("CUDA interop is already initialized");
    }

    try{
        if(handoffInfo.externalMemoryFd < 0 || handoffInfo.externalSemaphoreFd < 0 ||
           handoffInfo.externalMemoryAllocationSize == 0 || handoffInfo.externalBufferSize == 0){
            throw std::runtime_error("CUDA handoff information is incomplete");
        }

        mCudaDevice = findMatchingCudaDevice(handoffInfo);
        checkCuda(cudaSetDevice(mCudaDevice), "cudaSetDevice for Vulkan-matched GPU");

        cudaExternalMemoryHandleDesc memoryHandleDesc{};
        memoryHandleDesc.type = cudaExternalMemoryHandleTypeOpaqueFd;
        memoryHandleDesc.handle.fd = handoffInfo.externalMemoryFd;
        memoryHandleDesc.size = handoffInfo.externalMemoryAllocationSize;
        memoryHandleDesc.flags = handoffInfo.externalMemoryDedicated ? cudaExternalMemoryDedicated : 0;

        cudaError_t result = cudaImportExternalMemory(&mExternalMemory, &memoryHandleDesc);
        if(result != cudaSuccess){
            throw std::runtime_error(
                std::string("cudaImportExternalMemory: ") + cudaGetErrorString(result)
            );
        }
        handoffInfo.externalMemoryFd = -1;

        cudaExternalMemoryBufferDesc bufferDesc{};
        bufferDesc.offset = 0;
        bufferDesc.size = handoffInfo.externalBufferSize;

        void* mappedBuffer = nullptr;
        checkCuda(
            cudaExternalMemoryGetMappedBuffer(&mappedBuffer, mExternalMemory, &bufferDesc),
            "cudaExternalMemoryGetMappedBuffer"
        );
        mPixelBuffer = static_cast<glm::u8vec4*>(mappedBuffer);

        cudaExternalSemaphoreHandleDesc semaphoreHandleDesc{};
        semaphoreHandleDesc.type = cudaExternalSemaphoreHandleTypeOpaqueFd;
        semaphoreHandleDesc.handle.fd = handoffInfo.externalSemaphoreFd;

        result = cudaImportExternalSemaphore(&mReadySemaphore, &semaphoreHandleDesc);
        if(result != cudaSuccess){
            throw std::runtime_error(
                std::string("cudaImportExternalSemaphore: ") + cudaGetErrorString(result)
            );
        }
        handoffInfo.externalSemaphoreFd = -1;
    }
    catch(...){
        closeFd(handoffInfo.externalMemoryFd);
        closeFd(handoffInfo.externalSemaphoreFd);
        destroyResources();
        throw;
    }
}

void CudaInterop::signalReady(){
    if(mReadySemaphore == nullptr){
        throw std::runtime_error("CUDA interop is not initialized");
    }

    cudaExternalSemaphoreSignalParams signalParams{};
    checkCuda(
        cudaSignalExternalSemaphoresAsync(&mReadySemaphore, &signalParams, 1, nullptr),
        "cudaSignalExternalSemaphoresAsync"
    );
}

void CudaInterop::destroyResources(){
    if(mCudaDevice >= 0){
        cudaSetDevice(mCudaDevice);
    }
    if(mPixelBuffer != nullptr){
        cudaFree(mPixelBuffer);
        mPixelBuffer = nullptr;
    }
    if(mReadySemaphore != nullptr){
        cudaDestroyExternalSemaphore(mReadySemaphore);
        mReadySemaphore = nullptr;
    }
    if(mExternalMemory != nullptr){
        cudaDestroyExternalMemory(mExternalMemory);
        mExternalMemory = nullptr;
    }
    mCudaDevice = -1;
}
