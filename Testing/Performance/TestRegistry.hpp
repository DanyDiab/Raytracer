#pragma once

#include "Util/TestTypes.hpp"
#include "PerformanceScene.hpp"

#include <vector>

namespace Performance {

std::vector<TestCase> getPerformanceTests(const PerformanceConfig& config);

} // namespace Performance
