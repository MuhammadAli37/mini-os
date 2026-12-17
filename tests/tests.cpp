#include "CPUScheduler.h"
#include "DeadlockManager.h"
#include "FileSystem.h"
#include "MemoryManager.h"
#include "ProcessManager.h"
#include "Shell.h"

#include <cmath>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

int failures = 0;
int checks = 0;

#define CHECK(condition) do { \
    ++checks; \
    if (!(condition)) { \
        ++failures; \
        std::cerr << "FAIL " << __FILE__ << ':' << __LINE__ << ": " #condition "\n"; \
    } \
} while (false)

void testProcessManagement() {
    minios::ProcessManager manager;
    const int pid = manager.createProcess("editor", 5, 2, 1);
    CHECK(pid == 1);
    CHECK(manager.findProcess(pid) != nullptr);
    CHECK(manager.findProcess(pid)->state == minios::ProcessState::Ready);
    CHECK(manager.suspendProcess(pid));
    CHECK(manager.findProcess(pid)->state == minios::ProcessState::Waiting);
    CHECK(manager.findProcess(pid)->suspended);
    CHECK(manager.resumeProcess(pid));
    CHECK(manager.findProcess(pid)->state == minios::ProcessState::Ready);
    CHECK(manager.terminateProcess(pid));
    CHECK(manager.findProcess(pid)->state == minios::ProcessState::Terminated);
    CHECK(!manager.terminateProcess(pid));
    CHECK(manager.schedulableProcesses().empty());

    const int worker = manager.createProcess("worker", 3, 1);
    bool completed = false;
    CHECK(manager.executeProcess(worker, 2, completed));
    CHECK(!completed);
    CHECK(manager.findProcess(worker)->remainingTime == 1);
    CHECK(manager.findProcess(worker)->state == minios::ProcessState::Ready);
    CHECK(manager.executeProcess(worker, 1, completed));
    CHECK(completed);
    CHECK(manager.findProcess(worker)->state == minios::ProcessState::Terminated);

    bool rejected = false;
    try { manager.createProcess("bad", 0, 1); }
    catch (const std::invalid_argument&) { rejected = true; }
    CHECK(rejected);
}

std::vector<minios::Process> schedulingProcesses() {
    minios::ProcessManager manager;
    manager.createProcess("A", 5, 2, 0);
    manager.createProcess("B", 3, 1, 1);
    return manager.schedulableProcesses();
}

void testScheduling() {
    minios::CPUScheduler scheduler;
    const auto processes = schedulingProcesses();

    const auto fcfs = scheduler.schedule(processes, minios::SchedulingAlgorithm::FCFS);
    CHECK(fcfs.metrics.size() == 2);
    CHECK(fcfs.metrics[0].completionTime == 5);
    CHECK(fcfs.metrics[0].waitingTime == 0);
    CHECK(fcfs.metrics[1].completionTime == 8);
    CHECK(fcfs.metrics[1].waitingTime == 4);
    CHECK(std::abs(fcfs.averageWaitingTime - 2.0) < 0.0001);

    const auto sjf = scheduler.schedule(processes, minios::SchedulingAlgorithm::SJF);
    CHECK(sjf.timeline.front().pid == 1); // B has not arrived at time zero.

    const auto priority = scheduler.schedule(processes, minios::SchedulingAlgorithm::Priority);
    CHECK(priority.timeline.front().pid == 1); // Priority does not bypass arrival time.

    const auto rr = scheduler.schedule(processes, minios::SchedulingAlgorithm::RoundRobin, 2);
    CHECK(rr.timeline.size() == 5);
    CHECK(rr.metrics[0].completionTime == 8);
    CHECK(rr.metrics[0].waitingTime == 3);
    CHECK(rr.metrics[1].completionTime == 7);
    CHECK(rr.metrics[1].waitingTime == 3);

    minios::Process delayed{9, "delayed", 4, 2, 2, 0, 0,
                            minios::ProcessState::Ready, false};
    const auto idle = scheduler.schedule({delayed}, minios::SchedulingAlgorithm::FCFS);
    CHECK(idle.timeline.size() == 2);
    CHECK(idle.timeline[0].pid == 0 && idle.timeline[0].start == 0 && idle.timeline[0].end == 4);

    bool rejected = false;
    try { scheduler.schedule(processes, minios::SchedulingAlgorithm::RoundRobin, 0); }
    catch (const std::invalid_argument&) { rejected = true; }
    CHECK(rejected);
}

void testMemoryManagement() {
    minios::MemoryManager memory(100);
    std::string error;
    CHECK(memory.allocate(1, 20, minios::AllocationStrategy::FirstFit, error));
    CHECK(memory.allocate(2, 30, minios::AllocationStrategy::BestFit, error));
    CHECK(memory.usedMemory() == 50);
    CHECK(memory.availableMemory() == 50);
    CHECK(!memory.allocate(1, 10, minios::AllocationStrategy::WorstFit, error));
    CHECK(memory.deallocate(1, error));
    CHECK(memory.externalFragmentation() == 20);
    CHECK(memory.allocate(3, 40, minios::AllocationStrategy::WorstFit, error));
    CHECK(!memory.allocate(4, 31, minios::AllocationStrategy::FirstFit, error));
    CHECK(memory.deallocate(2, error));
    CHECK(memory.deallocate(3, error));
    CHECK(memory.blocks().size() == 1);
    CHECK(memory.availableMemory() == 100);
}

void testFileSystem() {
    minios::FileSystem fs;
    std::string error, data;
    CHECK(fs.createDirectory("docs", error));
    CHECK(fs.changeDirectory("docs", error));
    CHECK(fs.currentPath() == "/docs");
    CHECK(fs.createFile("notes.txt", error));
    CHECK(fs.writeFile("notes.txt", "hello", false, error));
    CHECK(fs.writeFile("notes.txt", " world", true, error));
    CHECK(fs.readFile("notes.txt", data, error));
    CHECK(data == "hello world");
    CHECK(fs.rename("notes.txt", "course.txt", error));
    CHECK(fs.list("", error).size() == 1);
    CHECK(!fs.remove(".", error));
    CHECK(fs.remove("course.txt", error));
    CHECK(fs.changeDirectory("/", error));
    CHECK(fs.remove("docs", error));
    CHECK(fs.list("/", error).empty());
    CHECK(!fs.readFile("missing", data, error));
}

void testDeadlockManagement() {
    minios::DeadlockManager manager;
    const auto safe = manager.checkSafety();
    CHECK(safe.safe);
    CHECK(safe.sequence.size() == 5);
    std::string error;
    CHECK(manager.requestResources(1, {1, 0, 2}, error));
    CHECK(manager.checkSafety().safe);
    CHECK(manager.releaseResources(1, {1, 0, 2}, error));
    CHECK(!manager.requestResources(1, {9, 0, 0}, error));
    manager.loadUnsafeDemo();
    CHECK(!manager.checkSafety().safe);
    CHECK(manager.configure(2, 2, error));
    CHECK(manager.setMaximum(0, {2, 1}, error));
    CHECK(manager.setAllocation(0, {1, 0}, error));
    CHECK(!manager.setAllocation(0, {3, 0}, error));
    CHECK(!manager.setAvailable({1}, error));
}

void testShellIntegrationAndInvalidInput() {
    std::istringstream input;
    std::ostringstream output;
    minios::Shell shell(input, output);
    CHECK(shell.executeLine("createprocess demo 4 1 0"));
    CHECK(shell.executeLine("allocate 1 64 best"));
    CHECK(shell.executeLine("run 1 1"));
    CHECK(shell.executeLine("schedule rr 2"));
    CHECK(shell.executeLine("mkdir work"));
    CHECK(shell.executeLine("touch work/file.txt"));
    CHECK(shell.executeLine("write work/file.txt \"sample text\""));
    CHECK(shell.executeLine("cat work/file.txt"));
    CHECK(shell.executeLine("not-a-command"));
    CHECK(shell.executeLine("createprocess bad nope 1"));
    CHECK(!shell.executeLine("exit"));
    const std::string text = output.str();
    CHECK(text.find("Process created") != std::string::npos);
    CHECK(text.find("Average waiting time") != std::string::npos);
    CHECK(text.find("sample text") != std::string::npos);
    CHECK(text.find("Unknown command") != std::string::npos);
    CHECK(text.find("must be valid integers") != std::string::npos);
}

} // namespace

int main() {
    testProcessManagement();
    testScheduling();
    testMemoryManagement();
    testFileSystem();
    testDeadlockManagement();
    testShellIntegrationAndInvalidInput();
    std::cout << "Executed " << checks << " checks; " << failures << " failed.\n";
    return failures == 0 ? 0 : 1;
}

