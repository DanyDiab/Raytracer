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


    // we reject dirty working trees to ensure that testing is reproducible
    if(git.isDirty){
        throw std::runtime_error("Working Tree Is Dirty! Please make a commit to run performance tests!");
    }
    const std::vector<Performance::TestOutcome> testOutcomes =
        Performance::runTests(Performance::getPerformanceTests());

    bool testsPassed = true;
    for (const Performance::TestOutcome& test : testOutcomes) {
        const bool passed = test.status == Performance::TestStatus::passed;
        testsPassed = testsPassed && passed;
        std::cout << "Test " << test.name << ": " << (passed ? "passed" : "failed") << '\n';
        for (const Performance::Metric& metric : test.result.metrics) {
            std::cout << "  " << metric.name << ": ";
            std::visit([](const auto& value) { std::cout << value; }, metric.value);
            if (!metric.unit.empty()) {
                std::cout << ' ' << metric.unit;
            }
            std::cout << '\n';
        }
        if (!passed) {
            std::cerr << "  Error: " << test.error << '\n';
        }
    }

    Performance::appendRunLog(
        std::filesystem::path(PERFORMANCE_LOG_PATH),
        PERFORMANCE_BUILD_TYPE,
        git,
        system,
        testOutcomes
    );

    return testsPassed ? 0 : 1;
}
