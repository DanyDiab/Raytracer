#pragma once

#include <array>
#include <cstdint>

// CudaInterop::init consumes the FDs, setting each field to -1 after import.
struct CudaHandoffInfo{
    std::array<std::uint8_t, 16> vulkanDeviceUuid{};
    int externalMemoryFd = -1;
    int externalSemaphoreFd = -1;
    std::uint64_t externalMemoryAllocationSize = 0;
    std::uint64_t externalBufferSize = 0;
    bool externalMemoryDedicated = false;
    bool swapRedBlue = false;
};
