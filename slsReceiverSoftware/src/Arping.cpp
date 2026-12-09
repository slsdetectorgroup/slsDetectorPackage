// SPDX-License-Identifier: LGPL-3.0-or-other
// Copyright (C) 2021 Contributors to the SLS Detector Package

#include "Arping.h"

#include <cerrno>
#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <sstream>
#include <sys/wait.h>
#include <unistd.h>

// gettid added in glibc 2.30
#if __GLIBC__ == 2 && __GLIBC_MINOR__ < 30
#include <sys/syscall.h>
#define gettid() syscall(SYS_gettid)
#endif

namespace sls {

namespace {
std::string ToCommandString(const std::vector<std::string> &args) {
    std::ostringstream os;
    for (size_t i = 0; i != args.size(); ++i) {
        os << (i == 0 ? "" : " ") << args[i];
    }
    return os.str();
}
} // namespace

Arping::Arping() {}

Arping::~Arping() {
    if (IsRunning()) {
        Stop();
    }
}

void Arping::SetInterfacesAndIps(const int index, const std::string &interface,
                                 const std::string &ip) {

    if (interface.empty() || ip.empty()) {
        throw RuntimeError("Could not arping. Interface name and ip not "
                           "set up for interface " +
                           std::to_string(index));
    }
    commands[index] = {"arping", "-c", "1", "-U", "-I", interface, ip};
}

pid_t Arping::GetThreadId() const { return threadId; }

bool Arping::IsRunning() const { return runningFlag; }

void Arping::Start() {
    TestForErrors();

    {
        std::lock_guard<std::mutex> lock(mtx);
        stopRequested = false;
    }
    try {
        arpingThread = std::thread(&Arping::ThreadExecution, this);
    } catch (...) {
        throw RuntimeError("Could not start arping thread");
    }
    runningFlag = true;
}

void Arping::Stop() {
    {
        std::lock_guard<std::mutex> lock(mtx);
        stopRequested = true;
    }
    cv.notify_one();
    // waits at most for one arping run to finish
    if (arpingThread.joinable()) {
        arpingThread.join();
    }
    runningFlag = false;
}

void Arping::ThreadExecution() {
    threadId = gettid();
    LOG(logINFOBLUE) << "Created [ Arping Thread, Tid: " << threadId << " ]";

    const auto interval = std::chrono::seconds(60);
    std::unique_lock<std::mutex> lock(mtx);
    while (!stopRequested) {
        // dont hold the lock while arping
        lock.unlock();
        std::string error = ExecuteCommands();
        if (!error.empty()) {
            LOG(logERROR) << error;
        }
        lock.lock();
        cv.wait_for(lock, interval, [this] { return stopRequested; });
    }

    LOG(logINFOBLUE) << "Exiting [ Arping Thread, Tid: " << threadId << " ]";
    threadId = 0;
}

void Arping::TestForErrors() {
    // atleast one interface must be set up
    if (commands[0].empty()) {
        throw RuntimeError(
            "Could not arping. Interface not set up in arping thread");
    }
    // test if arping commands throw an error
    std::string error = ExecuteCommands();
    if (!error.empty()) {
        throw RuntimeError(error);
    }
}

std::string Arping::ExecuteCommands() {
    for (const auto &args : commands) {
        // empty if 2nd interface not enabled
        if (args.empty())
            continue;
        std::string error = RunArping(args);
        if (!error.empty())
            return error;
    }
    return std::string();
}

std::string Arping::RunArping(const std::vector<std::string> &args) {
    const std::string cmd = ToCommandString(args);
    LOG(logDEBUG1) << "Executing Arping Command: " << cmd;

    // build argv before fork, the child must not allocate
    std::vector<char *> argv;
    for (const auto &arg : args) {
        argv.push_back(const_cast<char *>(arg.c_str()));
    }
    argv.push_back(nullptr);

    // pipe to get arping output (stdout and stderr)
    int pipefd[2];
    if (pipe2(pipefd, O_CLOEXEC) == -1) {
        std::ostringstream os;
        os << "Could not arping (" << cmd << ") : pipe fail ("
           << strerror(errno) << ')';
        return os.str();
    }

    pid_t pid = fork();

    // child process: only async-signal-safe calls until exec.
    // All other fds of the receiver are close-on-exec.
    if (pid == 0) {
        // dup2 clears close-on-exec on stdout and stderr
        dup2(pipefd[1], STDOUT_FILENO);
        dup2(pipefd[1], STDERR_FILENO);
        execvp(argv[0], argv.data());
        // only reached if exec failed
        const char msg[] = "Could not execute arping (not installed or not "
                           "in PATH?)\n";
        ssize_t ignored = write(STDERR_FILENO, msg, sizeof(msg) - 1);
        (void)ignored;
        _exit(127);
    }

    // parent process
    close(pipefd[1]);
    if (pid == -1) {
        int err = errno;
        close(pipefd[0]);
        std::ostringstream os;
        os << "Could not arping (" << cmd << ") : fork fail (" << strerror(err)
           << ')';
        return os.str();
    }

    // read output until child closes pipe
    std::string output;
    char buffer[MAX_STR_LENGTH];
    while (true) {
        ssize_t n = read(pipefd[0], buffer, sizeof(buffer));
        if (n > 0) {
            if (output.size() < MAX_STR_LENGTH)
                output.append(buffer, n);
        } else if (n == -1 && errno == EINTR) {
            continue;
        } else {
            break;
        }
    }
    close(pipefd[0]);

    // reap child, check exit status
    int status = 0;
    pid_t ret = 0;
    while ((ret = waitpid(pid, &status, 0)) == -1 && errno == EINTR) {
    }
    if (ret == -1) {
        std::ostringstream os;
        os << "Could not arping (" << cmd << ") : waitpid fail ("
           << strerror(errno) << ')';
        return os.str();
    }

    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        LOG(logDEBUG) << output;
        return std::string();
    }

    std::ostringstream os;
    os << "Could not arping (" << cmd << ") : ";
    if (WIFEXITED(status)) {
        os << "exit code " << WEXITSTATUS(status);
    } else {
        os << "terminated abnormally";
    }
    // first line of output
    std::string msg = output.substr(0, output.find('\n'));
    if (!msg.empty())
        os << " [" << msg << ']';
    return os.str();
}

} // namespace sls
