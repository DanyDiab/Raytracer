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

std::string utcTimestamp() {
    const auto now = std::chrono::system_clock::now();
    const auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()
    ) % 1000;
    const std::time_t time = std::chrono::system_clock::to_time_t(now);

    std::tm utc{};
    if (gmtime_r(&time, &utc) == nullptr) {
        throw std::runtime_error("Failed to convert run timestamp to UTC");
    }

    std::ostringstream timestamp;
    timestamp << std::put_time(&utc, "%Y-%m-%dT%H:%M:%S")
              << '.' << std::setfill('0') << std::setw(3) << milliseconds.count()
              << 'Z';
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

Json makeTestJson(const TestOutcome& test) {
    Json metrics = Json::object();
    for (const Metric& metric : test.result.metrics) {
        if (metric.name.empty()) {
            throw std::invalid_argument("Metric names must not be empty");
        }
        if (metrics.contains(metric.name)) {
            throw std::invalid_argument("Duplicate metric name in test '" + test.name + "'");
        }
        metrics[metric.name] = {
            {"value", toJson(metric.value)},
            {"unit", metric.unit}
        };
    }

    Json result = {
        {"name", test.name},
        {"status", test.status == TestStatus::passed ? "passed" : "failed"},
        {"metrics", std::move(metrics)}
    };
    if (test.status == TestStatus::failed) {
        result["error"] = test.error;
    }
    return result;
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
    std::size_t failedTests = 0;
    for (const TestOutcome& test : tests) {
        testRecords.push_back(makeTestJson(test));
        if (test.status == TestStatus::failed) {
            ++failedTests;
        }
    }

    const Json record = {
        {"schema_version", 1},
        {"timestamp_utc", utcTimestamp()},
        {"build_type", buildType},
        {"git", {
            {"commit", git.commitHash},
            {"dirty", git.isDirty}
        }},
        {"system", makeSystemInfoJson(system)},
        {"status", failedTests == 0 ? "passed" : "failed"},
        {"test_count", tests.size()},
        {"failed_test_count", failedTests},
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
