#pragma once

#include "Util/GitInfo.hpp"
#include "Util/SystemInfo.hpp"
#include "Util/TestTypes.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace Performance {

void appendRunLog(
    const std::filesystem::path& path,
    const std::string& buildType,
    const gitInfo& git,
    const systemInfo& system,
    const std::vector<TestOutcome>& tests
);

} // namespace Performance
