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
    info.isDirty = !CommandRunner::run({
        "git", "status", "--porcelain", "--untracked-files=normal"
    }).empty();
    return info;
}
