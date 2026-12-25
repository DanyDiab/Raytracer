#include "GitInfo.hpp"
#include "CommandRunner.hpp"

#include <stdexcept>
#include <string>

namespace {

std::string trimLineEnding(std::string value) {
    while (!value.empty() && (value.back() == '\n' || value.back() == '\r')) {
        value.pop_back();
    }
    return value;
}

}

gitInfo getGitInfo() {
    gitInfo info;
    info.commitHash = trimLineEnding(CommandRunner::run({"git", "rev-parse", "HEAD"}));
    // The JSONL output is generated data, so it must not block later benchmark runs.
    info.isDirty = !CommandRunner::run({
        "git", "status", "--porcelain", "--untracked-files=normal", "--",
        ":(top)**", ":(top,exclude)Testing/Performance/PerformanceLog.jsonl"
    }).empty();
    return info;
}
