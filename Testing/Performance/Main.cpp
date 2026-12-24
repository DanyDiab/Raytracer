#include "GitInfo.hpp"
#include "SystemInfo.hpp"

#include <iostream>

int main() {
    const gitInfo git = getGitInfo();
    const systemInfo system = getSystemInfo();

    std::cout << "Commit: " << git.commitHash << '\n'
              << "Working tree dirty: " << (git.isDirty ? "yes" : "no") << '\n'
              << "CPU: " << system.cpuModel << '\n'
              << "Logical cores: " << system.logicalCores << '\n'
              << "RAM bytes: " << system.ramBytes << '\n'
              << "OS: " << system.os << '\n'
              << "Kernel: " << system.kernel << '\n'
              << "CUDA version: " << system.cudaVersion << '\n';

    for (const gpuInfo& gpu : system.gpus) {
        std::cout << "GPU " << gpu.index << ": " << gpu.name
                  << " (driver " << gpu.driverVersion
                  << ", memory bytes " << gpu.memoryBytes << ")\n";
    }

    return 0;
}
