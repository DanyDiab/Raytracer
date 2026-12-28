#pragma once

#include "TestTypes.hpp"

#include <vector>

namespace Performance {

std::vector<TestOutcome> runTests(const std::vector<TestCase>& tests);

} // namespace Performance
