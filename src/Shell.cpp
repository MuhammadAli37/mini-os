#include "Shell.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace minios {
namespace {

std::string joinFrom(const std::vector<std::string>& values, std::size_t start) {
    std::string result;
    for (std::size_t i = start; i < values.size(); ++i) {
        if (!result.empty()) result += ' ';
        result += values[i];
    }
    return result;
}

} // namespace

Shell::Shell(std::istream& input, std::ostream& output)
    : in_(input), out_(output), memoryManager_(1024) {}

Shell::Shell() : Shell(std::cin, std::cout) {}

ProcessManager& Shell::processManager() noexcept { return processManager_; }
CPUScheduler& Shell::scheduler() noexcept { return scheduler_; }
MemoryManager& Shell::memoryManager() noexcept { return memoryManager_; }
FileSystem& Shell::fileSystem() noexcept { return fileSystem_; }
DeadlockManager& Shell::deadlockManager() noexcept { return deadlockManager_; }
const ProcessManager& Shell::processManager() const noexcept { return processManager_; }
const MemoryManager& Shell::memoryManager() const noexcept { return memoryManager_; }
const FileSystem& Shell::fileSystem() const noexcept { return fileSystem_; }
const DeadlockManager& Shell::deadlockManager() const noexcept { return deadlockManager_; }

void Shell::run() {
    printBanner();
    std::string line;
    while (true) {
        out_ << "MiniOS:" << fileSystem_.currentPath() << "> " << std::flush;
        if (!std::getline(in_, line)) {
            out_ << "\nInput closed. Shutting down MiniOS.\n";
            break;
        }
        if (!executeLine(line)) break;
    }
}

void Shell::printBanner() {
    out_ << "========================================\n"
         << "             MINI OS v1.0\n"
         << "       C++ Operating System Simulator\n"
         << "========================================\n\n"
         << "Initializing MiniOS...\n"
         << "Loading Process Manager... OK\n"
         << "Loading Memory Manager...  OK\n"
         << "Loading File System...     OK\n"
         << "Loading CPU Scheduler...   OK\n"
         << "Loading Deadlock Manager...OK\n\n"
         << "MiniOS successfully initialized! Type 'help' for commands.\n\n";
}

std::string Shell::lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return text;
}

bool Shell::parseInt(const std::string& text, int& value) {
    try {
        std::size_t consumed = 0;
        const long long parsed = std::stoll(text, &consumed);
        if (consumed != text.size() || parsed < -2147483648LL || parsed > 2147483647LL) {
            return false;
        }
        value = static_cast<int>(parsed);
        return true;
    } catch (...) {
        return false;
    }
}

std::vector<std::string> Shell::tokenize(const std::string& line, std::string& error) {
    std::vector<std::string> tokens;
    std::string token;
    char quote = '\0';
    bool escaping = false;
    bool active = false;
    for (const char c : line) {
        if (escaping) {
            token += c;
            escaping = false;
            active = true;
        } else if (c == '\\' && quote != '\0') {
            escaping = true;
        } else if (quote != '\0') {
            if (c == quote) quote = '\0';
            else token += c;
            active = true;
        } else if (c == '"' || c == '\'') {
            quote = c;
            active = true;
        } else if (std::isspace(static_cast<unsigned char>(c))) {
            if (active) {
                tokens.push_back(token);
                token.clear();
                active = false;
            }
        } else {
            token += c;
            active = true;
        }
    }
    if (escaping) token += '\\';
    if (quote != '\0') {
        error = "unclosed quote";
        return {};
    }
    if (active) tokens.push_back(token);
    error.clear();
    return tokens;
}

void Shell::printHelp() const {
    out_ << "\nPROCESS COMMANDS\n"
         << "  ps                                      List process control blocks\n"
         << "  createprocess <name> <burst> <priority> [arrival]\n"
         << "  run <pid> [time-units]                  Execute a process (default: 1)\n"
         << "  kill <pid> | suspend <pid> | resume <pid>\n\n"
         << "CPU SCHEDULING\n"
         << "  schedule fcfs|sjf|priority\n"
         << "  schedule rr [quantum]\n\n"
         << "MEMORY COMMANDS (RAM size: 1024 bytes)\n"
         << "  memory                                  Show blocks and fragmentation\n"
         << "  allocate <pid> <bytes> [first|best|worst]\n"
         << "  deallocate <pid>\n\n"
         << "VIRTUAL FILE SYSTEM\n"
         << "  ls [path] | pwd | mkdir <path> | cd <path> | touch <path>\n"
         << "  cat <path> | write [-a] <path> <text> | rm <path>\n"
         << "  rename <path> <new-name>\n\n"
         << "DEADLOCK / BANKER'S ALGORITHM\n"
         << "  deadlock [check|show|demo safe|demo unsafe]\n"
         << "  deadlock configure <processes> <resources>\n"
         << "  deadlock available <r1> ...\n"
         << "  deadlock maximum|allocation <process-index> <r1> ...\n"
         << "  deadlock request|release <process-index> <r1> ...\n\n"
         << "SYSTEM COMMANDS\n"
         << "  systeminfo | clear | help | exit\n"
         << "Tip: quote names or text containing spaces, e.g. write note \"hello world\".\n\n";
}

void Shell::printProcesses() const {
    const auto& processes = processManager_.processes();
    if (processes.empty()) {
        out_ << "No processes have been created.\n";
        return;
    }
    out_ << std::left << std::setw(6) << "PID" << std::setw(18) << "NAME"
         << std::setw(10) << "ARRIVAL" << std::setw(8) << "BURST"
         << std::setw(10) << "REMAIN" << std::setw(10) << "PRIORITY"
         << std::setw(12) << "MEMORY" << "STATE\n";
    out_ << std::string(84, '-') << '\n';
    for (const Process& p : processes) {
        std::string state = p.suspended ? "Waiting (suspended)" : toString(p.state);
        out_ << std::left << std::setw(6) << p.pid << std::setw(18) << p.name.substr(0, 17)
             << std::setw(10) << p.arrivalTime << std::setw(8) << p.burstTime
             << std::setw(10) << p.remainingTime << std::setw(10) << p.priority
             << std::setw(12) << p.memoryBytes << state << '\n';
    }
}

void Shell::printSchedule(const ScheduleResult& result) const {
    out_ << "\nAlgorithm: " << result.algorithm << "\n\n";
    out_ << std::left << std::setw(7) << "PID" << std::setw(10) << "Arrival"
         << std::setw(8) << "Burst" << std::setw(10) << "Waiting"
         << std::setw(12) << "Turnaround" << "Completion\n";
    out_ << std::string(59, '-') << '\n';
    for (const ProcessMetrics& m : result.metrics) {
        out_ << std::left << std::setw(7) << m.pid << std::setw(10) << m.arrivalTime
             << std::setw(8) << m.burstTime << std::setw(10) << m.waitingTime
             << std::setw(12) << m.turnaroundTime << m.completionTime << '\n';
    }
    out_ << std::fixed << std::setprecision(2)
         << "Average waiting time:    " << result.averageWaitingTime << '\n'
         << "Average turnaround time: " << result.averageTurnaroundTime << "\n\n"
         << "Gantt chart:\n";
    for (const ScheduleEntry& entry : result.timeline) {
        out_ << '[' << entry.start << " -- "
             << (entry.pid == 0 ? "IDLE" : "P" + std::to_string(entry.pid))
             << " -- " << entry.end << ']';
    }
    out_ << "\n\n";
}

void Shell::printMemory() const {
    out_ << "RAM: total=" << memoryManager_.totalMemory()
         << " bytes, used=" << memoryManager_.usedMemory()
         << " bytes, available=" << memoryManager_.availableMemory()
         << " bytes, external fragmentation=" << memoryManager_.externalFragmentation()
         << " bytes\n";
    out_ << std::left << std::setw(12) << "START" << std::setw(12) << "END"
         << std::setw(12) << "SIZE" << "OWNER\n" << std::string(45, '-') << '\n';
    for (const MemoryBlock& block : memoryManager_.blocks()) {
        out_ << std::left << std::setw(12) << block.start
             << std::setw(12) << (block.start + block.size - 1)
             << std::setw(12) << block.size;
        if (block.pid) out_ << "P" << *block.pid;
        else out_ << "FREE";
        out_ << '\n';
    }
}

void Shell::printDeadlock() const {
    const auto required = deadlockManager_.need();
    out_ << "Available:";
    for (int value : deadlockManager_.available()) out_ << ' ' << value;
    out_ << "\n\n" << std::left << std::setw(8) << "Process" << std::setw(18)
         << "Allocation" << std::setw(18) << "Maximum" << "Need\n";
    out_ << std::string(62, '-') << '\n';
    for (std::size_t p = 0; p < deadlockManager_.processCount(); ++p) {
        auto vectorText = [](const std::vector<int>& values) {
            std::ostringstream stream;
            for (std::size_t i = 0; i < values.size(); ++i) {
                if (i) stream << ' ';
                stream << values[i];
            }
            return stream.str();
        };
        out_ << std::left << std::setw(8) << ("P" + std::to_string(p))
             << std::setw(18) << vectorText(deadlockManager_.allocation()[p])
             << std::setw(18) << vectorText(deadlockManager_.maximum()[p])
             << vectorText(required[p]) << '\n';
    }
    const SafetyResult result = deadlockManager_.checkSafety();
    out_ << "State: " << (result.safe ? "SAFE" : "UNSAFE / potential deadlock") << '\n';
    if (!result.sequence.empty()) {
        out_ << (result.safe ? "Safe sequence: " : "Processes able to finish: ");
        for (std::size_t i = 0; i < result.sequence.size(); ++i) {
            if (i) out_ << " -> ";
            out_ << 'P' << result.sequence[i];
        }
        out_ << '\n';
    }
}

void Shell::commandCreateProcess(const std::vector<std::string>& args) {
    if (args.size() < 4 || args.size() > 5) {
        out_ << "Usage: createprocess <name> <burst> <priority> [arrival]\n";
        return;
    }
    int burst = 0, priority = 0, arrival = 0;
    if (!parseInt(args[2], burst) || !parseInt(args[3], priority) ||
        (args.size() == 5 && !parseInt(args[4], arrival))) {
        out_ << "Error: burst, priority, and arrival must be valid integers.\n";
        return;
    }
    try {
        const int pid = processManager_.createProcess(args[1], burst, priority, arrival);
        out_ << "Process created: P" << pid << " (" << args[1] << ").\n";
    } catch (const std::invalid_argument& error) {
        out_ << "Error: " << error.what() << ".\n";
    }
}

void Shell::commandSchedule(const std::vector<std::string>& args) {
    if (args.size() < 2 || args.size() > 3) {
        out_ << "Usage: schedule fcfs|sjf|priority OR schedule rr [quantum]\n";
        return;
    }
    const std::string name = lower(args[1]);
    SchedulingAlgorithm algorithm;
    int quantum = 2;
    if (name == "fcfs") algorithm = SchedulingAlgorithm::FCFS;
    else if (name == "sjf") algorithm = SchedulingAlgorithm::SJF;
    else if (name == "priority") algorithm = SchedulingAlgorithm::Priority;
    else if (name == "rr") algorithm = SchedulingAlgorithm::RoundRobin;
    else {
        out_ << "Error: unknown scheduling algorithm.\n";
        return;
    }
    if (args.size() == 3 && (name != "rr" || !parseInt(args[2], quantum))) {
        out_ << "Error: only Round Robin accepts an integer quantum.\n";
        return;
    }
    const auto processes = processManager_.schedulableProcesses();
    if (processes.empty()) {
        out_ << "No ready processes to schedule.\n";
        return;
    }
    try {
        printSchedule(scheduler_.schedule(processes, algorithm, quantum));
    } catch (const std::invalid_argument& error) {
        out_ << "Error: " << error.what() << ".\n";
    }
}

void Shell::commandAllocate(const std::vector<std::string>& args) {
    if (args.size() < 3 || args.size() > 4) {
        out_ << "Usage: allocate <pid> <bytes> [first|best|worst]\n";
        return;
    }
    int pid = 0, bytes = 0;
    if (!parseInt(args[1], pid) || !parseInt(args[2], bytes) || bytes <= 0) {
        out_ << "Error: PID and bytes must be positive integers.\n";
        return;
    }
    Process* process = processManager_.findProcess(pid);
    if (!process || process->state == ProcessState::Terminated) {
        out_ << "Error: active process not found.\n";
        return;
    }
    AllocationStrategy strategy = AllocationStrategy::FirstFit;
    if (args.size() == 4) {
        const std::string name = lower(args[3]);
        if (name == "best") strategy = AllocationStrategy::BestFit;
        else if (name == "worst") strategy = AllocationStrategy::WorstFit;
        else if (name != "first") {
            out_ << "Error: strategy must be first, best, or worst.\n";
            return;
        }
    }
    std::string error;
    if (!memoryManager_.allocate(pid, static_cast<std::size_t>(bytes), strategy, error)) {
        out_ << "Error: " << error << ".\n";
        return;
    }
    processManager_.setMemory(pid, static_cast<std::size_t>(bytes));
    out_ << bytes << " bytes allocated to P" << pid << ".\n";
}

void Shell::commandDeadlock(const std::vector<std::string>& args) {
    if (args.size() == 1 || lower(args[1]) == "check" || lower(args[1]) == "show") {
        printDeadlock();
        return;
    }
    const std::string operation = lower(args[1]);
    if (operation == "demo") {
        if (args.size() != 3 || (lower(args[2]) != "safe" && lower(args[2]) != "unsafe")) {
            out_ << "Usage: deadlock demo safe|unsafe\n";
            return;
        }
        if (lower(args[2]) == "safe") deadlockManager_.loadSafeDemo();
        else deadlockManager_.loadUnsafeDemo();
        printDeadlock();
        return;
    }
    if (operation == "configure") {
        int processes = 0, resources = 0;
        if (args.size() != 4 || !parseInt(args[2], processes) ||
            !parseInt(args[3], resources) || processes <= 0 || resources <= 0) {
            out_ << "Usage: deadlock configure <positive-processes> <positive-resources>\n";
            return;
        }
        std::string error;
        if (!deadlockManager_.configure(static_cast<std::size_t>(processes),
                                        static_cast<std::size_t>(resources), error)) {
            out_ << "Error: " << error << ".\n";
        } else {
            out_ << "Deadlock model configured. Set maximums, allocations, and availability.\n";
        }
        return;
    }

    const bool hasProcess = operation == "maximum" || operation == "allocation" ||
                            operation == "request" || operation == "release";
    const bool available = operation == "available";
    if (!hasProcess && !available) {
        out_ << "Error: unknown deadlock operation. Type 'help' for syntax.\n";
        return;
    }
    const std::size_t valueStart = hasProcess ? 3 : 2;
    int process = 0;
    if (hasProcess && (args.size() < 4 || !parseInt(args[2], process) || process < 0)) {
        out_ << "Error: a non-negative process index is required.\n";
        return;
    }
    if (args.size() != valueStart + deadlockManager_.resourceCount()) {
        out_ << "Error: expected " << deadlockManager_.resourceCount()
             << " resource values.\n";
        return;
    }
    std::vector<int> values;
    for (std::size_t i = valueStart; i < args.size(); ++i) {
        int value = 0;
        if (!parseInt(args[i], value) || value < 0) {
            out_ << "Error: resources must be non-negative integers.\n";
            return;
        }
        values.push_back(value);
    }
    std::string error;
    bool success = false;
    if (operation == "available") success = deadlockManager_.setAvailable(values, error);
    else if (operation == "maximum") success = deadlockManager_.setMaximum(process, values, error);
    else if (operation == "allocation") success = deadlockManager_.setAllocation(process, values, error);
    else if (operation == "request") success = deadlockManager_.requestResources(process, values, error);
    else success = deadlockManager_.releaseResources(process, values, error);
    if (!success) out_ << "Error: " << error << ".\n";
    else out_ << "Deadlock model updated successfully.\n";
}

bool Shell::executeLine(const std::string& line) {
    std::string parseError;
    const std::vector<std::string> args = tokenize(line, parseError);
    if (!parseError.empty()) {
        out_ << "Error: " << parseError << ".\n";
        return true;
    }
    if (args.empty()) return true;
    const std::string command = lower(args[0]);

    if (command == "exit" || command == "quit") {
        out_ << "Shutting down MiniOS. Goodbye!\n";
        return false;
    }
    if (command == "help") printHelp();
    else if (command == "clear" || command == "cls") out_ << std::string(50, '\n');
    else if (command == "systeminfo") {
        std::size_t active = 0;
        for (const Process& p : processManager_.processes())
            if (p.state != ProcessState::Terminated) ++active;
        out_ << "MiniOS 1.0 | C++17 user-space OS simulator | Platform: Windows 10/11\n"
             << "Processes: " << active << " active / " << processManager_.processes().size()
             << " total | RAM: " << memoryManager_.usedMemory() << "/"
             << memoryManager_.totalMemory() << " bytes\n";
    } else if (command == "ps") printProcesses();
    else if (command == "createprocess") commandCreateProcess(args);
    else if (command == "schedule") commandSchedule(args);
    else if (command == "run") {
        int pid = 0, timeUnits = 1;
        if (args.size() < 2 || args.size() > 3 || !parseInt(args[1], pid) || pid <= 0 ||
            (args.size() == 3 && (!parseInt(args[2], timeUnits) || timeUnits <= 0))) {
            out_ << "Usage: run <positive-pid> [positive-time-units]\n";
        } else {
            bool completed = false;
            if (!processManager_.executeProcess(pid, timeUnits, completed)) {
                out_ << "Error: process is missing, suspended, or already terminated.\n";
            } else if (completed) {
                if (memoryManager_.isAllocated(pid)) {
                    std::string ignored;
                    memoryManager_.deallocate(pid, ignored);
                }
                if (Process* process = processManager_.findProcess(pid)) process->memoryBytes = 0;
                out_ << "P" << pid << " ran and completed; state is Terminated.\n";
            } else {
                out_ << "P" << pid << " ran for " << timeUnits
                     << " unit(s) and returned to Ready with "
                     << processManager_.findProcess(pid)->remainingTime << " remaining.\n";
            }
        }
    }
    else if (command == "kill" || command == "suspend" || command == "resume" ||
             command == "deallocate") {
        int pid = 0;
        if (args.size() != 2 || !parseInt(args[1], pid) || pid <= 0) {
            out_ << "Usage: " << command << " <positive-pid>\n";
        } else if (command == "kill") {
            if (!processManager_.terminateProcess(pid)) out_ << "Error: active process not found.\n";
            else {
                if (memoryManager_.isAllocated(pid)) {
                    std::string ignored;
                    memoryManager_.deallocate(pid, ignored);
                    if (Process* process = processManager_.findProcess(pid)) process->memoryBytes = 0;
                }
                out_ << "P" << pid << " terminated; its memory was released.\n";
            }
        } else if (command == "suspend") {
            out_ << (processManager_.suspendProcess(pid) ? "Process suspended.\n"
                                                        : "Error: process cannot be suspended.\n");
        } else if (command == "resume") {
            out_ << (processManager_.resumeProcess(pid) ? "Process resumed.\n"
                                                       : "Error: process is not suspended.\n");
        } else {
            std::string error;
            if (!memoryManager_.deallocate(pid, error)) out_ << "Error: " << error << ".\n";
            else {
                processManager_.setMemory(pid, 0);
                out_ << "Memory for P" << pid << " deallocated.\n";
            }
        }
    } else if (command == "memory") printMemory();
    else if (command == "allocate") commandAllocate(args);
    else if (command == "pwd") out_ << fileSystem_.currentPath() << '\n';
    else if (command == "ls") {
        if (args.size() > 2) out_ << "Usage: ls [path]\n";
        else {
            std::string error;
            const auto entries = fileSystem_.list(args.size() == 2 ? args[1] : "", error);
            if (!error.empty()) out_ << "Error: " << error << ".\n";
            else if (entries.empty()) out_ << "Directory is empty.\n";
            else for (const FileInfo& entry : entries)
                out_ << (entry.directory ? "<DIR> " : "      ") << std::setw(24)
                     << std::left << entry.name << entry.size
                     << (entry.directory ? " entries" : " bytes") << '\n';
        }
    } else if (command == "mkdir" || command == "touch" || command == "cd" ||
               command == "cat" || command == "rm") {
        if (args.size() != 2) {
            out_ << "Usage: " << command << " <path>\n";
        } else {
            std::string error, data;
            bool success = false;
            if (command == "mkdir") success = fileSystem_.createDirectory(args[1], error);
            else if (command == "touch") success = fileSystem_.createFile(args[1], error);
            else if (command == "cd") success = fileSystem_.changeDirectory(args[1], error);
            else if (command == "cat") success = fileSystem_.readFile(args[1], data, error);
            else success = fileSystem_.remove(args[1], error);
            if (!success) out_ << "Error: " << error << ".\n";
            else if (command == "cat") out_ << data << '\n';
            else out_ << "Operation completed successfully.\n";
        }
    } else if (command == "write") {
        bool append = false;
        std::size_t pathIndex = 1;
        if (args.size() > 1 && args[1] == "-a") { append = true; pathIndex = 2; }
        if (args.size() <= pathIndex + 0 || args.size() < pathIndex + 2) {
            out_ << "Usage: write [-a] <path> <text>\n";
        } else {
            std::string error;
            if (!fileSystem_.writeFile(args[pathIndex], joinFrom(args, pathIndex + 1), append, error))
                out_ << "Error: " << error << ".\n";
            else out_ << "File " << (append ? "appended" : "written") << " successfully.\n";
        }
    } else if (command == "rename") {
        if (args.size() != 3) out_ << "Usage: rename <path> <new-name>\n";
        else {
            std::string error;
            if (!fileSystem_.rename(args[1], args[2], error)) out_ << "Error: " << error << ".\n";
            else out_ << "Entry renamed successfully.\n";
        }
    } else if (command == "deadlock") commandDeadlock(args);
    else out_ << "Unknown command: " << args[0] << ". Type 'help' for a command list.\n";
    return true;
}

} // namespace minios
