#pragma once

#include <string>

struct gitInfo {
    std::string commitHash;
    bool isDirty = false;
};

gitInfo getGitInfo();
