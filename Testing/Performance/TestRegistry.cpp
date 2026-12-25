#include "TestRegistry.hpp"

#include "TestInstances/tempTest.hpp"

namespace Performance {

std::vector<TestCase> getPerformanceTests() {
    return {
        {"tempTest", TestInstances::tempTest}
    };
}

} // namespace Performance
