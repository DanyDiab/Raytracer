#include "CommandRunner.hpp"

#include <cerrno>
#include <stdexcept>
#include <system_error>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

namespace CommandRunner {

std::string run(const std::vector<std::string>& arguments) {
    if (arguments.empty() || arguments.front().empty()) {
        throw std::invalid_argument("CommandRunner::run requires an executable");
    }

    std::vector<char*> argv;
    argv.reserve(arguments.size() + 1);
    for (const std::string& argument : arguments) {
        argv.push_back(const_cast<char*>(argument.c_str()));
    }
    argv.push_back(nullptr);

    int outputPipe[2];
    if (pipe(outputPipe) == -1) {
        throw std::system_error(errno, std::generic_category(), "pipe");
    }

    const pid_t child = fork();
    if (child == -1) {
        const int error = errno;
        close(outputPipe[0]);
        close(outputPipe[1]);
        throw std::system_error(error, std::generic_category(), "fork");
    }

    if (child == 0) {
        close(outputPipe[0]);
        if (dup2(outputPipe[1], STDOUT_FILENO) == -1) {
            _exit(126);
        }
        close(outputPipe[1]);
        execvp(argv[0], argv.data());
        _exit(errno == ENOENT ? 127 : 126);
    }

    close(outputPipe[1]);

    std::string output;
    char buffer[4096];
    
    while (true) {
        const ssize_t bytesRead = read(outputPipe[0], buffer, sizeof(buffer));
        if (bytesRead > 0) {
            output.append(buffer, static_cast<std::size_t>(bytesRead));
        } else if (bytesRead == 0) {
            break;
        } else if (errno != EINTR) {
            const int error = errno;
            close(outputPipe[0]);
            int ignoredStatus = 0;
            while (waitpid(child, &ignoredStatus, 0) == -1 && errno == EINTR) {
            }
            throw std::system_error(error, std::generic_category(), "read child output");
        }
    }
    close(outputPipe[0]);

    int status = 0;
    while (waitpid(child, &status, 0) == -1) {
        if (errno != EINTR) {
            throw std::system_error(errno, std::generic_category(), "waitpid");
        }
    }

    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        const std::string reason = WIFEXITED(status)
            ? "exit status " + std::to_string(WEXITSTATUS(status))
            : "terminated by signal";
        throw std::runtime_error("Command '" + arguments.front() + "' failed with " + reason);
    }

    return output;
}

} // namespace CommandRunner
