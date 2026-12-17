#pragma once

#include <optional>
#include <string>
#include <vector>

namespace minios {

enum class ProcessState { New, Ready, Running, Waiting, Terminated };

std::string toString(ProcessState state);

struct Process {
    int pid{};
    std::string name;
    int arrivalTime{};
    int burstTime{};
    int remainingTime{};
    int priority{};
    std::size_t memoryBytes{};
    ProcessState state{ProcessState::New};
    bool suspended{false};
};

class ProcessManager {
public:
    int createProcess(const std::string& name, int burstTime, int priority,
                      int arrivalTime = 0);
    bool terminateProcess(int pid);
    bool suspendProcess(int pid);
    bool resumeProcess(int pid);
    bool executeProcess(int pid, int timeUnits, bool& completed);
    bool setState(int pid, ProcessState state);
    bool setMemory(int pid, std::size_t bytes);
    Process* findProcess(int pid);
    const Process* findProcess(int pid) const;
    std::vector<Process> schedulableProcesses() const;
    const std::vector<Process>& processes() const noexcept;

private:
    int nextPid_{1};
    std::vector<Process> processes_;
};

} // namespace minios

