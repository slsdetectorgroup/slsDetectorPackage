// SPDX-License-Identifier: LGPL-3.0-or-other
// Copyright (C) 2021 Contributors to the SLS Detector Package

#include "Arping.h"

#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <dirent.h>
#include <signal.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <vector>

namespace sls {

// gettid added in glibc 2.30
#if __GLIBC__ == 2 && __GLIBC_MINOR__ < 30
#include <sys/syscall.h>
#define gettid() syscall(SYS_gettid)
#endif

// close all fds inherited from the receiver (zmq/udp/tcp sockets) except
// stdin/out/err, so the child does not keep the receiver's ports bound
// (eg. zmq socket cannot be bound again after rx_zmqhwm/rx_zmqport change)
static void CloseInheritedFds() {
    std::vector<int> fds;
    if (DIR *dir = opendir("/proc/self/fd")) {
        int dfd = dirfd(dir);
        while (struct dirent *e = readdir(dir)) {
            int fd = atoi(e->d_name);
            if (fd > STDERR_FILENO && fd != dfd)
                fds.push_back(fd);
        }
        closedir(dir);
    } else {
        // fallback if /proc not available
        for (long fd = STDERR_FILENO + 1; fd < sysconf(_SC_OPEN_MAX); ++fd)
            fds.push_back(static_cast<int>(fd));
    }
    for (int fd : fds)
        close(fd);
}

Arping::Arping() {}

Arping::~Arping() {
    if (IsRunning()) {
        StopProcess();
    }
}

void Arping::SetInterfacesAndIps(const int index, const std::string &interface,
                                 const std::string &ip) {

    if (interface.empty() || ip.empty()) {
        throw RuntimeError("Could not arping. Interface name and ip not "
                           "set up for interface " +
                           std::to_string(index));
    }
    // create commands to arping
    std::ostringstream os;
    os << "arping -c 1 -U -I " << interface << " " << ip;
    std::string cmd = os.str();
    commands[index] = cmd;
}

pid_t Arping::GetProcessId() const { return childPid; }

bool Arping::IsRunning() const { return runningFlag; }

void Arping::StartProcess() {
    // No SIGCHLD handler reaping all children (wait(NULL)): it would reap the
    // popen child before pclose, making pclose fail with ECHILD ("No child
    // processes"). The arping child process is reaped in StopProcess instead.

    // test once to throw exception if arping failed
    TestForErrors();

    // Needs to be a fork and udp socket deleted after Listening threads
    // done running to prevent udp socket cannot bind because of popen
    // that forks
    childPid = fork();
    // child process
    if (childPid == 0) {
        CloseInheritedFds();
        LOG(logINFOBLUE) << "Created [ Arping Process, Tid: " << gettid()
                         << " ]";
        ProcessExecution();
    }
    // parent process
    else if (childPid > 0) {
        runningFlag = true;
    }
    // error
    else {
        throw RuntimeError("Could not start arping Process");
    }
}

void Arping::StopProcess() {
    LOG(logINFOBLUE) << "Exiting [ Arping Process ]";

    if (kill(childPid, SIGTERM)) {
        throw RuntimeError("Could not kill the arping Process");
    }
    // reap only the arping child to prevent a zombie
    while (waitpid(childPid, nullptr, 0) == -1 && errno == EINTR) {
    }
    runningFlag = false;
}

void Arping::ProcessExecution() {
    while (true) {
        std::string error = ExecuteCommands();
        // just print (was already tested at Process start)
        if (!error.empty()) {
            LOG(logERROR) << error;
        }
        const auto interval = std::chrono::seconds(60);
        std::this_thread::sleep_for(interval);
    }
}

void Arping::TestForErrors() {
    // atleast one interface must be set up
    if (commands[0].empty()) {
        throw RuntimeError(
            "Could not arping. Interface not set up in arping Process");
    }
    // test if arping commands throw an error
    std::string error = ExecuteCommands();
    if (!error.empty()) {
        throw RuntimeError(error);
    }
}

std::string Arping::ExecuteCommands() {
    for (auto cmd : commands) {

        // empty if 2nd interface not enabled
        if (cmd.empty())
            continue;

        LOG(logDEBUG1) << "Executing Arping Command: " << cmd;

        // execute command (stderr redirected to get arping error message)
        FILE *sysFile = popen((cmd + " 2>&1").c_str(), "r");
        if (sysFile == NULL) {
            std::ostringstream os;
            os << "Could not Arping (" << cmd << " ) : Popen fail ("
               << strerror(errno) << ')';
            return os.str();
        }

        // copy output
        char output[MAX_STR_LENGTH] = {0};
        fgets(output, sizeof(output), sysFile);
        output[sizeof(output) - 1] = '\0';

        // check exit status of command
        int status = pclose(sysFile);
        if (status == -1) {
            std::ostringstream os;
            os << "Could not arping (" << cmd << ") : pclose fail ("
               << strerror(errno) << ')';
            return os.str();
        } else if (status != 0) {
            std::ostringstream os;
            os << "Could not arping (" << cmd << ") : ";
            if (WIFEXITED(status)) {
                os << "exit code " << WEXITSTATUS(status);
            } else {
                os << "terminated abnormally";
            }
            std::string msg(output);
            if (!msg.empty() && msg.back() == '\n')
                msg.pop_back();
            if (!msg.empty())
                os << " [" << msg << ']';
            return os.str();
        } else {
            LOG(logDEBUG) << output;
        }
    }

    return std::string();
}

} // namespace sls
