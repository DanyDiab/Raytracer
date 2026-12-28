#include "TestRunner.hpp"

#include <exception>
#include <iostream>
#include <utility>

namespace Performance {

std::vector<TestOutcome> runTests(const std::vector<TestCase>& tests) {
    std::vector<TestOutcome> outcomes;
    outcomes.reserve(tests.size());

    for (const TestCase& test : tests) {
        TestOutcome outcome;
        outcome.name = test.name;
        std::cout << "Running performance test: " << test.name << std::endl;

        if (!test.run) {
            outcome.status = TestStatus::failed;
            outcome.error = "Test has no function";
            outcomes.push_back(std::move(outcome));
            continue;
        }

        try {
            outcome.result = test.run();
            if (!outcome.result.testName.empty()) {
                outcome.name = outcome.result.testName;
                std::cout << "Performance test result name: " << outcome.name << std::endl;
            }
        } catch (const std::exception& exception) {
            outcome.status = TestStatus::failed;
            outcome.error = exception.what();
        } catch (...) {
            outcome.status = TestStatus::failed;
            outcome.error = "Unknown exception";
        }

        outcomes.push_back(std::move(outcome));
    }

    return outcomes;
}

} // namespace Performance
