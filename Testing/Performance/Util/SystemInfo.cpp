#include "SystemInfo.hpp"

#include "CommandRunner.hpp"

#include <fstream>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {

std::string trim(std::string value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::string trimLineEndings(std::string value) {
    while (!value.empty() && (value.back() == '\n' || value.back() == '\r')) {
        value.pop_back();
    }
    return value;
}

std::string readCpuModel() {
    std::ifstream cpuInfo("/proc/cpuinfo");
    if (!cpuInfo) {
        return {};
    }

    std::string fallback;
    std::string line;
    while (std::getline(cpuInfo, line)) {
        const auto separator = line.find(':');
        if (separator == std::string::npos) {
            continue;
        }

        const std::string key = trim(line.substr(0, separator));
        const std::string value = trim(line.substr(separator + 1));
        if (key == "model name" && !value.empty()) {
            return value;
        }
        if (fallback.empty() && (key == "Hardware" || key == "Processor")) {
            fallback = value;
        }
    }
    return fallback;
}

std::uint64_t readRamBytes() {
    std::ifstream memInfo("/proc/meminfo");
    std::string line;
    while (std::getline(memInfo, line)) {
        if (line.rfind("MemTotal:", 0) != 0) {
            continue;
        }

        std::istringstream fields(line);
        std::string label;
        std::uint64_t value = 0;
        std::string unit;
        fields >> label >> value >> unit;
        if (unit == "kB") {
            return value * 1024;
        }
        return value;
    }
    return 0;
}

std::string readOsName() {
    std::ifstream osRelease("/etc/os-release");
    std::string line;
    while (std::getline(osRelease, line)) {
        if (line.rfind("PRETTY_NAME=", 0) != 0) {
            continue;
        }

        std::string value = line.substr(std::string("PRETTY_NAME=").size());
        if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
            value = value.substr(1, value.size() - 2);
        }
        return value;
    }
    return {};
}

std::vector<std::string> parseCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    bool quoted = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char character = line[i];
        if (character == '"') {
            if (quoted && i + 1 < line.size() && line[i + 1] == '"') {
                field += '"';
                ++i;
            } else {
                quoted = !quoted;
            }
        } else if (character == ',' && !quoted) {
            fields.push_back(trim(field));
            field.clear();
        } else {
            field += character;
        }
    }
    fields.push_back(trim(field));
    return fields;
}

std::vector<gpuInfo> readNvidiaGpus() {
    std::string output;
    try {
        output = CommandRunner::run({
            "nvidia-smi",
            "--query-gpu=index,name,driver_version,memory.total",
            "--format=csv,noheader,nounits"
        });
    } catch (const std::runtime_error&) {
        return {};
    }

    std::vector<gpuInfo> gpus;
    std::istringstream lines(output);
    std::string line;
    while (std::getline(lines, line)) {
        if (trim(line).empty()) {
            continue;
        }
        const std::vector<std::string> fields = parseCsvLine(line);
        if (fields.size() != 4) {
            throw std::runtime_error("Unexpected nvidia-smi CSV output");
        }

        gpuInfo gpu;
        gpu.index = static_cast<std::size_t>(std::stoul(fields[0]));
        gpu.name = fields[1];
        gpu.driverVersion = fields[2];
        gpu.memoryBytes = std::stoull(fields[3]) * 1024 * 1024;
        gpus.push_back(std::move(gpu));
    }
    return gpus;
}

std::string readCudaVersion() {
    std::string output;
    try {
        output = CommandRunner::run({"nvcc", "--version"});
    } catch (const std::runtime_error&) {
        return {};
    }

    static const std::regex releasePattern(R"(release ([0-9]+\.[0-9]+))");
    std::smatch match;
    if (std::regex_search(output, match, releasePattern)) {
        return match[1].str();
    }
    return {};
}

} // namespace

systemInfo getSystemInfo() {
    systemInfo info;
    info.cpuModel = readCpuModel();
    info.logicalCores = std::thread::hardware_concurrency();
    info.ramBytes = readRamBytes();
    info.os = readOsName();
    info.kernel = trimLineEndings(CommandRunner::run({"uname", "-sr"}));
    info.gpus = readNvidiaGpus();
    info.cudaVersion = readCudaVersion();
    return info;
}
