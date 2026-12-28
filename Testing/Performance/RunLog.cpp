#include "RunLog.hpp"

#include <nlohmann/json.hpp>

#include <chrono>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

namespace Performance {

namespace {

using Json = nlohmann::json;

std::string currentUtcTimestamp() {
    const std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm utcTime{};
#if defined(_WIN32)
    if (gmtime_s(&utcTime, &now) != 0) {
        throw std::runtime_error("Could not format performance log timestamp");
    }
#else
    if (gmtime_r(&now, &utcTime) == nullptr) {
        throw std::runtime_error("Could not format performance log timestamp");
    }
#endif

    std::ostringstream timestamp;
    timestamp << std::put_time(&utcTime, "%Y-%m-%dT%H:%M:%SZ");
    if (!timestamp) {
        throw std::runtime_error("Could not format performance log timestamp");
    }
    return timestamp.str();
}

Json toJson(const MetricValue& value) {
    return std::visit([](const auto& metricValue) -> Json {
        using Value = std::decay_t<decltype(metricValue)>;
        if constexpr (std::is_same_v<Value, double>) {
            if (!std::isfinite(metricValue)) {
                throw std::invalid_argument("Metric values must be finite JSON numbers");
            }
        }
        return metricValue;
    }, value);
}

Json makeSystemInfoJson(const systemInfo& system) {
    Json gpus = Json::array();
    for (const gpuInfo& gpu : system.gpus) {
        gpus.push_back({
            {"index", gpu.index},
            {"name", gpu.name},
            {"driver_version", gpu.driverVersion},
            {"memory_bytes", gpu.memoryBytes}
        });
    }

    return {
        {"cpu_model", system.cpuModel},
        {"logical_cores", system.logicalCores},
        {"ram_bytes", system.ramBytes},
        {"gpus", std::move(gpus)},
        {"os", system.os},
        {"kernel", system.kernel},
        {"cuda_version", system.cudaVersion}
    };
}

Json makeNamedValuesJson(const std::vector<Metric>& values, const std::string& testName) {
    Json result = Json::object();
    for (const Metric& metric : values) {
        if (metric.name.empty()) {
            throw std::invalid_argument("Metric names must not be empty");
        }
        if (result.contains(metric.name)) {
            throw std::invalid_argument("Duplicate result value name in test '" + testName + "'");
        }
        result[metric.name] = {
            {"value", toJson(metric.value)},
            {"unit", metric.unit}
        };
    }
    return result;
}

Json makeTestJson(const TestOutcome& test) {
    return {
        {"name", test.name},
        {"parameters", makeNamedValuesJson(test.result.parameters, test.name)},
        {"metrics", makeNamedValuesJson(test.result.metrics, test.name)}
    };
}

} // namespace

void appendRunLog(
    const std::filesystem::path& path,
    const std::string& buildType,
    const gitInfo& git,
    const systemInfo& system,
    const std::vector<TestOutcome>& tests
) {
    Json testRecords = Json::array();
    for (const TestOutcome& test : tests) {
        if (test.status == TestStatus::failed) {
            throw std::runtime_error(
                "Refusing to log failed performance test '" + test.name + "': " + test.error
            );
        }
        testRecords.push_back(makeTestJson(test));
    }

    const Json record = {
        {"schema_version", 1},
        {"timestamp_utc", currentUtcTimestamp()},
        {"build_type", buildType},
        {"git", {
            {"commit", git.commitHash},
            {"dirty", git.isDirty}
        }},
        {"system", makeSystemInfoJson(system)},
        {"tests", std::move(testRecords)}
    };

    std::ofstream log(path, std::ios::out | std::ios::app);
    if (!log) {
        throw std::runtime_error("Could not open performance log: " + path.string());
    }
    log << record.dump() << '\n';
    log.flush();
    if (!log) {
        throw std::runtime_error("Could not append to performance log: " + path.string());
    }
}

} // namespace Performance
