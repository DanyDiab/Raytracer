#include "./Util/GitInfo.hpp"
#include "./Util/SystemInfo.hpp"
#include "RunLog.hpp"
#include "TestRegistry.hpp"
#include "TestRunner.hpp"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <variant>
#include <vector>

#ifndef PERFORMANCE_LOG_PATH
#define PERFORMANCE_LOG_PATH "Testing/Performance/PerformanceLog.jsonl"
#endif
#ifndef PERFORMANCE_BUILD_TYPE
#define PERFORMANCE_BUILD_TYPE "unknown"
#endif

int main() {
    const gitInfo git = getGitInfo();
    const systemInfo system = getSystemInfo();

    std::cout << "Hardware Info: \n";

    std::cout << "CPU: " << system.cpuModel << '\n';
    for (const gpuInfo& gpu : system.gpus) {
        std::cout << "GPU " << gpu.index << ": " << gpu.name
                  << " (driver " << gpu.driverVersion
                  << ", memory bytes " << gpu.memoryBytes << ")\n";
    };
    std::cout << "Logical cores: " << system.logicalCores << '\n'
            << "RAM bytes: " << system.ramBytes << '\n';
    

    std::cout << "System Info: \n";
                  
    std::cout << "OS: " << system.os << '\n'
              << "Kernel: " << system.kernel << '\n'
              << "CUDA version: " << system.cudaVersion << '\n';

    std::cout << "Git Info: \n";
    
    std::cout << "Commit: " << git.commitHash << '\n'
              << "Working tree dirty: " << (git.isDirty ? "yes" : "no") << '\n';


    std::cout << "\n";

    // we reject dirty working trees to ensure that testing is reproducible
    if(git.isDirty){
        throw std::runtime_error("Working Tree Is Dirty! Please make a commit to run performance tests!");
    }
    
    const Performance::PerformanceConfig config;
    const std::vector<Performance::TestOutcome> testOutcomes =
        Performance::runTests(Performance::getPerformanceTests(config));

    for (const Performance::TestOutcome& test : testOutcomes) {
        if (test.status == Performance::TestStatus::failed) {
            throw std::runtime_error(
                "Performance test '" + test.name + "' failed: " + test.error
            );
        }
        for (const Performance::Metric& metric : test.result.metrics) {
            std::cout << "  " << metric.name << ": ";
            std::visit([](const auto& value) { std::cout << value; }, metric.value);
            if (!metric.unit.empty()) {
                std::cout << ' ' << metric.unit;
            }
            std::cout << '\n';
        }
    }

    Performance::appendRunLog(
        std::filesystem::path(PERFORMANCE_LOG_PATH),
        PERFORMANCE_BUILD_TYPE,
        git,
        system,
        testOutcomes
    );

    return 0;
}
