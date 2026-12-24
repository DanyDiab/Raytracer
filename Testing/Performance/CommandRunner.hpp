#pragma once

#include <string>
#include <vector>

namespace CommandRunner {

// Runs an executable with the supplied arguments and returns its standard output.
// Standard error is inherited. A non-zero exit status throws std::runtime_error.
std::string run(const std::vector<std::string>& arguments);

} // namespace CommandRunner
