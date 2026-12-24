#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct gpuInfo {
    std::size_t index = 0;
    std::string name;
    std::string driverVersion;
    std::uint64_t memoryBytes = 0;
};

struct systemInfo {
    std::string cpuModel;
    unsigned int logicalCores = 0;
    std::uint64_t ramBytes = 0;
    std::vector<gpuInfo> gpus;
    std::string os;
    std::string kernel;
    std::string cudaVersion;
};

// Queries Linux system details. NVIDIA GPU and CUDA compiler fields are optional
// and remain empty when their command-line tools are unavailable.
systemInfo getSystemInfo();
