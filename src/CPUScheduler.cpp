#include "CPUScheduler.h"

#include <algorithm>
#include <numeric>
#include <queue>
#include <stdexcept>
#include <unordered_map>

namespace minios {
namespace {

void addSlice(std::vector<ScheduleEntry>& timeline, int pid, int start, int end) {
    if (start == end) return;
    if (!timeline.empty() && timeline.back().pid == pid && timeline.back().end == start) {
        timeline.back().end = end;
    } else {
        timeline.push_back({pid, start, end});
    }
}

std::string algorithmName(SchedulingAlgorithm algorithm) {
    switch (algorithm) {
        case SchedulingAlgorithm::FCFS: return "First Come First Serve";
        case SchedulingAlgorithm::SJF: return "Shortest Job First";
        case SchedulingAlgorithm::RoundRobin: return "Round Robin";
        case SchedulingAlgorithm::Priority: return "Priority Scheduling";
    }
    return "Unknown";
}

} // namespace

ScheduleResult CPUScheduler::schedule(const std::vector<Process>& processes,
                                      SchedulingAlgorithm algorithm,
                                      int quantum) const {
    for (const Process& process : processes) {
        if (process.burstTime <= 0 || process.arrivalTime < 0) {
            throw std::invalid_argument("invalid process timing data");
        }
    }
    if (algorithm == SchedulingAlgorithm::RoundRobin) {
        if (quantum <= 0) throw std::invalid_argument("quantum must be positive");
        return roundRobin(processes, quantum);
    }
    return nonPreemptive(processes, algorithm);
}

ScheduleResult CPUScheduler::nonPreemptive(const std::vector<Process>& processes,
                                           SchedulingAlgorithm algorithm) const {
    ScheduleResult result;
    result.algorithm = algorithmName(algorithm);
    std::vector<Process> pending = processes;
    std::sort(pending.begin(), pending.end(), [](const Process& a, const Process& b) {
        if (a.arrivalTime != b.arrivalTime) return a.arrivalTime < b.arrivalTime;
        return a.pid < b.pid;
    });

    int time = 0;
    while (!pending.empty()) {
        std::vector<std::size_t> ready;
        for (std::size_t i = 0; i < pending.size(); ++i) {
            if (pending[i].arrivalTime <= time) ready.push_back(i);
        }
        if (ready.empty()) {
            const int next = pending.front().arrivalTime;
            addSlice(result.timeline, 0, time, next);
            time = next;
            continue;
        }

        std::size_t chosen = ready.front();
        for (const std::size_t candidate : ready) {
            const Process& a = pending[candidate];
            const Process& b = pending[chosen];
            bool better = false;
            if (algorithm == SchedulingAlgorithm::SJF) {
                better = a.burstTime < b.burstTime ||
                         (a.burstTime == b.burstTime &&
                          (a.arrivalTime < b.arrivalTime ||
                           (a.arrivalTime == b.arrivalTime && a.pid < b.pid)));
            } else if (algorithm == SchedulingAlgorithm::Priority) {
                better = a.priority < b.priority ||
                         (a.priority == b.priority &&
                          (a.arrivalTime < b.arrivalTime ||
                           (a.arrivalTime == b.arrivalTime && a.pid < b.pid)));
            } else {
                better = a.arrivalTime < b.arrivalTime ||
                         (a.arrivalTime == b.arrivalTime && a.pid < b.pid);
            }
            if (better) chosen = candidate;
        }

        const Process process = pending[chosen];
        const int start = time;
        time += process.burstTime;
        addSlice(result.timeline, process.pid, start, time);
        const int turnaround = time - process.arrivalTime;
        result.metrics.push_back({process.pid, process.arrivalTime, process.burstTime,
                                  turnaround - process.burstTime, turnaround, time});
        pending.erase(pending.begin() + static_cast<std::ptrdiff_t>(chosen));
    }
    finalize(result);
    return result;
}

ScheduleResult CPUScheduler::roundRobin(const std::vector<Process>& processes,
                                        int quantum) const {
    ScheduleResult result;
    result.algorithm = algorithmName(SchedulingAlgorithm::RoundRobin);
    std::vector<Process> sorted = processes;
    std::sort(sorted.begin(), sorted.end(), [](const Process& a, const Process& b) {
        if (a.arrivalTime != b.arrivalTime) return a.arrivalTime < b.arrivalTime;
        return a.pid < b.pid;
    });
    if (sorted.empty()) return result;

    std::vector<int> remaining(sorted.size());
    for (std::size_t i = 0; i < sorted.size(); ++i) remaining[i] = sorted[i].burstTime;
    std::vector<int> completion(sorted.size(), 0);
    std::queue<std::size_t> ready;
    std::size_t next = 0;
    int time = 0;

    while (next < sorted.size() || !ready.empty()) {
        if (ready.empty() && next < sorted.size() && time < sorted[next].arrivalTime) {
            addSlice(result.timeline, 0, time, sorted[next].arrivalTime);
            time = sorted[next].arrivalTime;
        }
        while (next < sorted.size() && sorted[next].arrivalTime <= time) ready.push(next++);
        if (ready.empty()) continue;

        const std::size_t current = ready.front();
        ready.pop();
        const int duration = std::min(quantum, remaining[current]);
        addSlice(result.timeline, sorted[current].pid, time, time + duration);
        time += duration;
        remaining[current] -= duration;
        while (next < sorted.size() && sorted[next].arrivalTime <= time) ready.push(next++);
        if (remaining[current] > 0) {
            ready.push(current);
        } else {
            completion[current] = time;
        }
    }

    for (std::size_t i = 0; i < sorted.size(); ++i) {
        const int turnaround = completion[i] - sorted[i].arrivalTime;
        result.metrics.push_back({sorted[i].pid, sorted[i].arrivalTime,
                                  sorted[i].burstTime,
                                  turnaround - sorted[i].burstTime,
                                  turnaround, completion[i]});
    }
    finalize(result);
    return result;
}

void CPUScheduler::finalize(ScheduleResult& result) {
    std::sort(result.metrics.begin(), result.metrics.end(),
              [](const ProcessMetrics& a, const ProcessMetrics& b) {
                  return a.pid < b.pid;
              });
    if (result.metrics.empty()) return;
    double wait = 0.0;
    double turnaround = 0.0;
    for (const ProcessMetrics& metric : result.metrics) {
        wait += metric.waitingTime;
        turnaround += metric.turnaroundTime;
    }
    result.averageWaitingTime = wait / static_cast<double>(result.metrics.size());
    result.averageTurnaroundTime = turnaround / static_cast<double>(result.metrics.size());
}

} // namespace minios

