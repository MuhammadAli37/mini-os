#pragma once

#include "ProcessManager.h"

#include <string>
#include <vector>

namespace minios {

enum class SchedulingAlgorithm { FCFS, SJF, RoundRobin, Priority };

struct ScheduleEntry {
    int pid{};
    int start{};
    int end{};
};

struct ProcessMetrics {
    int pid{};
    int arrivalTime{};
    int burstTime{};
    int waitingTime{};
    int turnaroundTime{};
    int completionTime{};
};

struct ScheduleResult {
    std::string algorithm;
    std::vector<ScheduleEntry> timeline;
    std::vector<ProcessMetrics> metrics;
    double averageWaitingTime{};
    double averageTurnaroundTime{};
};

class CPUScheduler {
public:
    ScheduleResult schedule(const std::vector<Process>& processes,
                            SchedulingAlgorithm algorithm,
                            int quantum = 2) const;

private:
    ScheduleResult nonPreemptive(const std::vector<Process>& processes,
                                 SchedulingAlgorithm algorithm) const;
    ScheduleResult roundRobin(const std::vector<Process>& processes,
                              int quantum) const;
    static void finalize(ScheduleResult& result);
};

} // namespace minios

