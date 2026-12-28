#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace Performance {

using MetricValue = std::variant<
    std::int64_t,
    std::uint64_t,
    double,
    bool,
    std::string
>;

struct Metric {
    std::string name;
    MetricValue value;
    std::string unit;

    template <typename Value>
    Metric(std::string metricName, Value&& metricValue, std::string metricUnit)
        : name(std::move(metricName)),
          value(makeMetricValue(std::forward<Value>(metricValue))),
          unit(std::move(metricUnit)) {}

private:
    template <typename Value>
    static MetricValue makeMetricValue(Value&& metricValue) {
        using Type = std::remove_cvref_t<Value>;
        if constexpr (std::is_same_v<Type, bool>) {
            return metricValue;
        } else if constexpr (std::is_integral_v<Type> && std::is_signed_v<Type>) {
            return static_cast<std::int64_t>(metricValue);
        } else if constexpr (std::is_integral_v<Type>) {
            return static_cast<std::uint64_t>(metricValue);
        } else if constexpr (std::is_floating_point_v<Type>) {
            return static_cast<double>(metricValue);
        } else if constexpr (std::is_convertible_v<Value, std::string>) {
            return std::string(std::forward<Value>(metricValue));
        } else {
            static_assert(std::is_same_v<Type, void>, "Unsupported performance metric value type");
        }
    }
};

struct TestResult {
    std::vector<Metric> parameters;
    std::vector<Metric> metrics;
    std::string testName;
};

using TestFunction = std::function<TestResult()>;

struct TestCase {
    std::string name;
    TestFunction run;
};

enum class TestStatus {
    passed,
    failed
};

struct TestOutcome {
    std::string name;
    TestStatus status = TestStatus::passed;
    TestResult result;
    std::string error;
};

} // namespace Performance
