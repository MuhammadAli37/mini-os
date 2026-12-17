#pragma once

#include "CPUScheduler.h"
#include "DeadlockManager.h"
#include "FileSystem.h"
#include "MemoryManager.h"
#include "ProcessManager.h"

#include <iosfwd>
#include <string>
#include <vector>

namespace minios {

class Shell {
public:
    explicit Shell(std::istream& input, std::ostream& output);
    Shell();
    void run();
    bool executeLine(const std::string& line);
    ProcessManager& processManager() noexcept;
    CPUScheduler& scheduler() noexcept;
    MemoryManager& memoryManager() noexcept;
    FileSystem& fileSystem() noexcept;
    DeadlockManager& deadlockManager() noexcept;
    const ProcessManager& processManager() const noexcept;
    const MemoryManager& memoryManager() const noexcept;
    const FileSystem& fileSystem() const noexcept;
    const DeadlockManager& deadlockManager() const noexcept;

private:
    static std::vector<std::string> tokenize(const std::string& line, std::string& error);
    static bool parseInt(const std::string& text, int& value);
    static std::string lower(std::string text);
    void printBanner();
    void printHelp() const;
    void printProcesses() const;
    void printSchedule(const ScheduleResult& result) const;
    void printMemory() const;
    void printDeadlock() const;
    void commandCreateProcess(const std::vector<std::string>& args);
    void commandSchedule(const std::vector<std::string>& args);
    void commandAllocate(const std::vector<std::string>& args);
    void commandDeadlock(const std::vector<std::string>& args);

    std::istream& in_;
    std::ostream& out_;
    ProcessManager processManager_;
    CPUScheduler scheduler_;
    MemoryManager memoryManager_;
    FileSystem fileSystem_;
    DeadlockManager deadlockManager_;
};

} // namespace minios
