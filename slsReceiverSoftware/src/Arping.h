// SPDX-License-Identifier: LGPL-3.0-or-other
// Copyright (C) 2021 Contributors to the SLS Detector Package
#pragma once
/**
 *@short creates/destroys a thread that arpings the interfaces slsReceiver is
 listening to every minute. Each arping is run as a fork + exec'd child
 process. All fds of the receiver are close-on-exec, so the child does not
 inherit any sockets or files.
 */

#include "receiver_defs.h"
#include "sls/logger.h"

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>
#include <unistd.h>
#include <vector>

namespace sls {

class Arping {

  public:
    Arping();
    ~Arping();

    void SetInterfacesAndIps(const int index, const std::string &interface,
                             const std::string &ip);
    pid_t GetThreadId() const;
    bool IsRunning() const;
    /** runs arping once (throws on error) and then starts the thread */
    void Start();
    void Stop();

  private:
    void TestForErrors();
    std::string ExecuteCommands();
    /** fork + exec arping, returns error message or empty string */
    std::string RunArping(const std::vector<std::string> &args);
    void ThreadExecution();

    /** arping arguments per interface, empty if interface not set up */
    std::vector<std::vector<std::string>> commands =
        std::vector<std::vector<std::string>>(MAX_NUMBER_OF_LISTENING_THREADS);
    std::thread arpingThread;
    std::mutex mtx;
    std::condition_variable cv;
    bool stopRequested{false};
    std::atomic<bool> runningFlag{false};
    std::atomic<pid_t> threadId{0};
};

} // namespace sls
