#include "ProcessManager.h"

#include <algorithm>
#include <iterator>
#include <stdexcept>

namespace minios {

std::string toString(ProcessState state) {
    switch (state) {
        case ProcessState::New: return "New";
        case ProcessState::Ready: return "Ready";
        case ProcessState::Running: return "Running";
        case ProcessState::Waiting: return "Waiting";
        case ProcessState::Terminated: return "Terminated";
    }
    return "Unknown";
}

int ProcessManager::createProcess(const std::string& name, int burstTime,
                                  int priority, int arrivalTime) {
    if (name.empty()) throw std::invalid_argument("process name cannot be empty");
    if (burstTime <= 0) throw std::invalid_argument("burst time must be positive");
    if (priority < 0) throw std::invalid_argument("priority cannot be negative");
    if (arrivalTime < 0) throw std::invalid_argument("arrival time cannot be negative");

    Process process{nextPid_++, name, arrivalTime, burstTime, burstTime, priority,
                    0, ProcessState::New, false};
    process.state = ProcessState::Ready;
    processes_.push_back(process);
    return process.pid;
}

bool ProcessManager::terminateProcess(int pid) {
    Process* process = findProcess(pid);
    if (!process || process->state == ProcessState::Terminated) return false;
    process->state = ProcessState::Terminated;
    process->remainingTime = 0;
    process->suspended = false;
    return true;
}

bool ProcessManager::suspendProcess(int pid) {
    Process* process = findProcess(pid);
    if (!process || process->state == ProcessState::Terminated || process->suspended) {
        return false;
    }
    process->suspended = true;
    process->state = ProcessState::Waiting;
    return true;
}

bool ProcessManager::resumeProcess(int pid) {
    Process* process = findProcess(pid);
    if (!process || process->state == ProcessState::Terminated || !process->suspended) {
        return false;
    }
    process->suspended = false;
    process->state = ProcessState::Ready;
    return true;
}

bool ProcessManager::executeProcess(int pid, int timeUnits, bool& completed) {
    Process* process = findProcess(pid);
    completed = false;
    if (!process || process->state == ProcessState::Terminated || process->suspended ||
        timeUnits <= 0) {
        return false;
    }
    process->state = ProcessState::Running;
    process->remainingTime = std::max(0, process->remainingTime - timeUnits);
    if (process->remainingTime == 0) {
        process->state = ProcessState::Terminated;
        completed = true;
    } else {
        process->state = ProcessState::Ready;
    }
    return true;
}

bool ProcessManager::setState(int pid, ProcessState state) {
    Process* process = findProcess(pid);
    if (!process || process->state == ProcessState::Terminated) return false;
    process->state = state;
    if (state == ProcessState::Terminated) {
        process->remainingTime = 0;
        process->suspended = false;
    }
    return true;
}

bool ProcessManager::setMemory(int pid, std::size_t bytes) {
    Process* process = findProcess(pid);
    if (!process || process->state == ProcessState::Terminated) return false;
    process->memoryBytes = bytes;
    return true;
}

Process* ProcessManager::findProcess(int pid) {
    const auto it = std::find_if(processes_.begin(), processes_.end(),
                                 [pid](const Process& p) { return p.pid == pid; });
    return it == processes_.end() ? nullptr : &*it;
}

const Process* ProcessManager::findProcess(int pid) const {
    const auto it = std::find_if(processes_.begin(), processes_.end(),
                                 [pid](const Process& p) { return p.pid == pid; });
    return it == processes_.end() ? nullptr : &*it;
}

std::vector<Process> ProcessManager::schedulableProcesses() const {
    std::vector<Process> result;
    std::copy_if(processes_.begin(), processes_.end(), std::back_inserter(result),
                 [](const Process& p) {
                     return p.state != ProcessState::Terminated && !p.suspended;
                 });
    return result;
}

const std::vector<Process>& ProcessManager::processes() const noexcept {
    return processes_;
}

} // namespace minios

