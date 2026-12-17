#include "api/MiniOSApi.h"
#include "api/Json.h"

#include <regex>
#include <stdexcept>
#include <string>
#include <vector>

namespace minios::web {
namespace {

constexpr const char* kFrontendOrigin = "http://localhost:5173";

void send(HttpResponse& response, const Json& value, int status = 200) {
    response.status = status;
    response.body = value.dump();
}
void error(HttpResponse& response, int status, const std::string& message) { send(response, {{"error", message}}, status); }
Json body(const HttpRequest& request) { return Json::parse(request.body.empty() ? "{}" : request.body); }
int requiredInt(const Json& value, const char* key) { return value.at(key).integer(); }
std::string requiredString(const Json& value, const char* key) { const auto result = value.at(key).string(); if (result.empty()) throw std::invalid_argument(std::string(key) + " cannot be empty"); return result; }

Json ints(const std::vector<int>& values) { Json result = Json::array(); for (int value : values) result.push(value); return result; }
Json matrix(const std::vector<std::vector<int>>& values) { Json result = Json::array(); for (const auto& row : values) result.push(ints(row)); return result; }
std::vector<int> toInts(const Json& value, const char* name) {
    std::vector<int> result;
    for (const Json& item : value.arrayValue()) { const int number = item.integer(); if (number < 0) throw std::invalid_argument(std::string(name) + " values cannot be negative"); result.push_back(number); }
    return result;
}
std::vector<std::vector<int>> toMatrix(const Json& value, const char* name) { std::vector<std::vector<int>> result; for (const Json& row : value.arrayValue()) result.push_back(toInts(row, name)); return result; }

Json processJson(const Process& process) {
    return {{"pid", process.pid}, {"name", process.name}, {"arrivalTime", process.arrivalTime},
            {"burstTime", process.burstTime}, {"remainingTime", process.remainingTime},
            {"priority", process.priority}, {"memoryBytes", process.memoryBytes},
            {"state", toString(process.state)}, {"suspended", process.suspended}};
}
Json memoryJson(const MemoryManager& memory) {
    Json blocks = Json::array();
    for (const auto& block : memory.blocks()) blocks.push({{"start", block.start}, {"end", block.start + block.size - 1}, {"size", block.size}, {"pid", block.pid ? Json(*block.pid) : Json(nullptr)}});
    return {{"total", memory.totalMemory()}, {"used", memory.usedMemory()}, {"available", memory.availableMemory()}, {"externalFragmentation", memory.externalFragmentation()}, {"blocks", blocks}};
}
Json deadlockJson(const DeadlockManager& manager) {
    const auto safety = manager.checkSafety();
    return {{"processCount", manager.processCount()}, {"resourceCount", manager.resourceCount()},
            {"available", ints(manager.available())}, {"allocation", matrix(manager.allocation())},
            {"maximum", matrix(manager.maximum())}, {"need", matrix(manager.need())},
            {"safe", safety.safe}, {"sequence", ints(safety.sequence)}};
}
Json scheduleJson(const ScheduleResult& result) {
    Json timeline = Json::array(), metrics = Json::array();
    for (const auto& entry : result.timeline) timeline.push({{"pid", entry.pid}, {"start", entry.start}, {"end", entry.end}});
    for (const auto& item : result.metrics) metrics.push({{"pid", item.pid}, {"arrivalTime", item.arrivalTime}, {"burstTime", item.burstTime}, {"waitingTime", item.waitingTime}, {"turnaroundTime", item.turnaroundTime}, {"completionTime", item.completionTime}});
    return {{"algorithm", result.algorithm}, {"timeline", timeline}, {"metrics", metrics}, {"averageWaitingTime", result.averageWaitingTime}, {"averageTurnaroundTime", result.averageTurnaroundTime}};
}
std::string joinPath(const std::string& parent, const std::string& name) { return parent.empty() || parent == "/" ? "/" + name : parent + "/" + name; }
Json fileTree(const FileSystem& files, const std::string& path, int depth = 0) {
    Json children = Json::array(); std::string problem;
    if (depth <= 24) for (const auto& entry : files.list(path, problem)) { const auto next = joinPath(path, entry.name); children.push(entry.directory ? fileTree(files, next, depth + 1) : Json{{"name", entry.name}, {"path", next}, {"directory", false}, {"size", entry.size}}); }
    return {{"name", path == "/" ? "/" : path.substr(path.find_last_of('/') + 1)}, {"path", path}, {"directory", true}, {"children", children}};
}
bool match(const std::string& path, const char* pattern, std::smatch& matches) { return std::regex_match(path, matches, std::regex(pattern)); }

} // namespace

MiniOSApi::MiniOSApi() : shell_(terminalInput_, terminalOutput_) {}

bool MiniOSApi::listen(const char* host, int port) {
    return server_.listen(host, port, [this](const HttpRequest& request, HttpResponse& response) { handleRequest(request, response); });
}

void MiniOSApi::handleRequest(const HttpRequest& request, HttpResponse& response) {
    const auto origin = request.headers.find("origin");
    if (origin != request.headers.end() && origin->second != kFrontendOrigin) { error(response, 403, "Origin is not allowed"); return; }
    if (origin != request.headers.end()) { response.headers["Access-Control-Allow-Origin"] = kFrontendOrigin; response.headers["Vary"] = "Origin"; }
    if (request.method == "OPTIONS") { response.status = 204; response.headers["Access-Control-Allow-Origin"] = kFrontendOrigin; response.headers["Access-Control-Allow-Methods"] = "GET, POST, PUT, DELETE, OPTIONS"; response.headers["Access-Control-Allow-Headers"] = "Content-Type"; return; }

    try {
        std::lock_guard<std::mutex> lock(mutex_);
        std::smatch route;
        if (request.method == "GET" && request.path == "/api/health") {
            send(response, {{"status", "ok"}, {"service", "MiniOS Web API"}, {"version", "1.0.0"}}); return;
        }
        if (request.method == "GET" && request.path == "/api/system") {
            int ready = 0, running = 0, waiting = 0, terminated = 0;
            const auto& processes = shell_.processManager().processes();
            for (const auto& p : processes) { if (p.state == ProcessState::Ready) ++ready; else if (p.state == ProcessState::Running) ++running; else if (p.state == ProcessState::Waiting) ++waiting; else if (p.state == ProcessState::Terminated) ++terminated; }
            send(response, {{"status", "online"}, {"totalProcesses", processes.size()}, {"readyProcesses", ready}, {"runningProcesses", running}, {"waitingProcesses", waiting}, {"terminatedProcesses", terminated}, {"memory", memoryJson(shell_.memoryManager())}, {"resources", deadlockJson(shell_.deadlockManager())}}); return;
        }
        if (request.method == "GET" && request.path == "/api/processes") {
            Json list = Json::array(); for (const auto& p : shell_.processManager().processes()) list.push(processJson(p)); send(response, {{"processes", list}}); return;
        }
        if (request.method == "POST" && request.path == "/api/processes") {
            const Json input = body(request); const std::string name = requiredString(input, "name"); const int burst = requiredInt(input, "burstTime"), priority = requiredInt(input, "priority"), arrival = input.intOr("arrivalTime", 0);
            if (name.size() > 64 || burst <= 0 || priority < 0 || arrival < 0) throw std::invalid_argument("name is limited to 64 characters; burstTime must be positive; priority and arrivalTime cannot be negative");
            const int pid = shell_.processManager().createProcess(name, burst, priority, arrival); send(response, processJson(*shell_.processManager().findProcess(pid)), 201); return;
        }
        if (request.method == "POST" && match(request.path, R"(^/api/processes/(\d+)/(suspend|resume)$)", route)) {
            const int pid = std::stoi(route[1]); const std::string action = route[2]; const bool ok = action == "suspend" ? shell_.processManager().suspendProcess(pid) : shell_.processManager().resumeProcess(pid);
            if (!ok) { error(response, 409, "Process cannot be " + action + "d"); return; } send(response, processJson(*shell_.processManager().findProcess(pid))); return;
        }
        if (request.method == "POST" && match(request.path, R"(^/api/processes/(\d+)/run$)", route)) {
            const int pid = std::stoi(route[1]), units = body(request).intOr("timeUnits", 1); if (units <= 0) throw std::invalid_argument("timeUnits must be positive"); bool completed = false;
            if (!shell_.processManager().executeProcess(pid, units, completed)) { error(response, 409, "Process is missing, suspended, or terminated"); return; }
            if (completed && shell_.memoryManager().isAllocated(pid)) { std::string ignored; shell_.memoryManager().deallocate(pid, ignored); shell_.processManager().setMemory(pid, 0); }
            send(response, processJson(*shell_.processManager().findProcess(pid))); return;
        }
        if (request.method == "DELETE" && match(request.path, R"(^/api/processes/(\d+)$)", route)) {
            const int pid = std::stoi(route[1]); if (!shell_.processManager().terminateProcess(pid)) { error(response, 404, "Active process not found"); return; }
            if (shell_.memoryManager().isAllocated(pid)) { std::string ignored; shell_.memoryManager().deallocate(pid, ignored); shell_.processManager().setMemory(pid, 0); } send(response, processJson(*shell_.processManager().findProcess(pid))); return;
        }
        if (request.method == "POST" && request.path == "/api/scheduling/run") {
            const Json input = body(request); const std::string name = requiredString(input, "algorithm"); SchedulingAlgorithm algorithm;
            if (name == "fcfs") algorithm = SchedulingAlgorithm::FCFS; else if (name == "sjf") algorithm = SchedulingAlgorithm::SJF; else if (name == "rr") algorithm = SchedulingAlgorithm::RoundRobin; else if (name == "priority") algorithm = SchedulingAlgorithm::Priority; else throw std::invalid_argument("algorithm must be fcfs, sjf, rr, or priority");
            const auto processes = shell_.processManager().schedulableProcesses(); if (processes.empty()) { error(response, 409, "No ready processes to schedule"); return; }
            send(response, scheduleJson(shell_.scheduler().schedule(processes, algorithm, input.intOr("quantum", 2)))); return;
        }
        if (request.method == "GET" && request.path == "/api/memory") { send(response, memoryJson(shell_.memoryManager())); return; }
        if (request.method == "POST" && request.path == "/api/memory/allocate") {
            const Json input = body(request); const int pid = requiredInt(input, "pid"), bytes = requiredInt(input, "bytes"); const std::string name = input.stringOr("strategy", "first");
            if (pid <= 0 || bytes <= 0) throw std::invalid_argument("pid and bytes must be positive"); AllocationStrategy strategy;
            if (name == "first") strategy = AllocationStrategy::FirstFit; else if (name == "best") strategy = AllocationStrategy::BestFit; else if (name == "worst") strategy = AllocationStrategy::WorstFit; else throw std::invalid_argument("strategy must be first, best, or worst");
            Process* process = shell_.processManager().findProcess(pid); if (!process || process->state == ProcessState::Terminated) { error(response, 404, "Active process not found"); return; }
            std::string problem; if (!shell_.memoryManager().allocate(pid, static_cast<std::size_t>(bytes), strategy, problem)) { error(response, 409, problem); return; } shell_.processManager().setMemory(pid, bytes); send(response, memoryJson(shell_.memoryManager()), 201); return;
        }
        if (request.method == "POST" && request.path == "/api/memory/deallocate") {
            const int pid = requiredInt(body(request), "pid"); std::string problem; if (!shell_.memoryManager().deallocate(pid, problem)) { error(response, 404, problem); return; } shell_.processManager().setMemory(pid, 0); send(response, memoryJson(shell_.memoryManager())); return;
        }
        if (request.method == "GET" && request.path == "/api/files") {
            const auto found = request.query.find("path"); const std::string path = found == request.query.end() ? shell_.fileSystem().currentPath() : found->second; std::string problem; const auto entries = shell_.fileSystem().list(path, problem); if (!problem.empty()) { error(response, 404, problem); return; }
            Json list = Json::array(); for (const auto& item : entries) list.push({{"name", item.name}, {"directory", item.directory}, {"size", item.size}, {"path", joinPath(path, item.name)}}); send(response, {{"currentPath", shell_.fileSystem().currentPath()}, {"path", path}, {"entries", list}, {"tree", fileTree(shell_.fileSystem(), "/")}}); return;
        }
        if (request.method == "POST" && request.path == "/api/files") {
            const Json input = body(request); const std::string path = requiredString(input, "path"), type = requiredString(input, "type"); std::string problem; bool ok;
            if (type == "file") ok = shell_.fileSystem().createFile(path, problem); else if (type == "directory") ok = shell_.fileSystem().createDirectory(path, problem); else throw std::invalid_argument("type must be file or directory");
            if (!ok) { error(response, 409, problem); return; } send(response, {{"message", type + " created"}}, 201); return;
        }
        if (request.method == "PUT" && request.path == "/api/files") {
            const Json input = body(request); const std::string action = requiredString(input, "action"), path = requiredString(input, "path"); std::string problem, data; bool ok;
            if (action == "write") ok = shell_.fileSystem().writeFile(path, input.stringOr("content", ""), input.boolOr("append", false), problem); else if (action == "rename") ok = shell_.fileSystem().rename(path, requiredString(input, "newName"), problem); else if (action == "cd") ok = shell_.fileSystem().changeDirectory(path, problem); else if (action == "read") ok = shell_.fileSystem().readFile(path, data, problem); else throw std::invalid_argument("action must be write, rename, cd, or read");
            if (!ok) { error(response, 409, problem); return; } send(response, {{"message", action + " completed"}, {"content", data}, {"currentPath", shell_.fileSystem().currentPath()}}); return;
        }
        if (request.method == "DELETE" && request.path == "/api/files") {
            const auto found = request.query.find("path"); if (found == request.query.end()) throw std::invalid_argument("path query parameter is required"); std::string problem; if (!shell_.fileSystem().remove(found->second, problem)) { error(response, 409, problem); return; } send(response, {{"message", "entry deleted"}}); return;
        }
        if (request.method == "GET" && request.path == "/api/deadlock") { send(response, deadlockJson(shell_.deadlockManager())); return; }
        if (request.method == "POST" && request.path == "/api/deadlock/configure") {
            const Json input = body(request); const int processes = requiredInt(input, "processes"), resources = requiredInt(input, "resources"); if (processes <= 0 || resources <= 0 || processes > 32 || resources > 16) throw std::invalid_argument("processes must be 1-32 and resources must be 1-16"); std::string problem; if (!shell_.deadlockManager().configure(processes, resources, problem)) { error(response, 400, problem); return; } send(response, deadlockJson(shell_.deadlockManager())); return;
        }
        if (request.method == "PUT" && request.path == "/api/deadlock") {
            const Json input = body(request);
            const auto available = toInts(input.at("available"), "available");
            const auto maximum = toMatrix(input.at("maximum"), "maximum");
            const auto allocation = toMatrix(input.at("allocation"), "allocation");
            auto& manager = shell_.deadlockManager();
            if (available.size() != manager.resourceCount() || maximum.size() != manager.processCount() || allocation.size() != manager.processCount()) throw std::invalid_argument("matrix dimensions do not match the configured model"); std::string problem;
            if (!manager.setAvailable(available, problem)) { error(response, 400, problem); return; } for (std::size_t i = 0; i < maximum.size(); ++i) if (!manager.setMaximum(i, maximum[i], problem)) { error(response, 400, problem); return; } for (std::size_t i = 0; i < allocation.size(); ++i) if (!manager.setAllocation(i, allocation[i], problem)) { error(response, 400, problem); return; } send(response, deadlockJson(manager)); return;
        }
        if (request.method == "POST" && request.path == "/api/deadlock/check") { send(response, deadlockJson(shell_.deadlockManager())); return; }
        if (request.method == "POST" && request.path == "/api/deadlock/demo") {
            const std::string state = requiredString(body(request), "state"); if (state == "safe") shell_.deadlockManager().loadSafeDemo(); else if (state == "unsafe") shell_.deadlockManager().loadUnsafeDemo(); else throw std::invalid_argument("state must be safe or unsafe"); send(response, deadlockJson(shell_.deadlockManager())); return;
        }
        if (request.method == "POST" && request.path == "/api/terminal/execute") {
            const std::string command = requiredString(body(request), "command"); if (command.size() > 4096) throw std::invalid_argument("command is too long"); terminalOutput_.str(""); terminalOutput_.clear(); const bool keepRunning = shell_.executeLine(command); send(response, {{"command", command}, {"output", terminalOutput_.str()}, {"continue", keepRunning}}); return;
        }
        error(response, 404, "API route not found");
    } catch (const std::invalid_argument& exception) { error(response, 400, exception.what()); }
      catch (const std::exception& exception) { error(response, 500, std::string("Backend error: ") + exception.what()); }
}

} // namespace minios::web
