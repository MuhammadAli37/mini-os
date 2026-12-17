#include "DeadlockManager.h"

#include <algorithm>

namespace minios {

DeadlockManager::DeadlockManager() { loadSafeDemo(); }

bool DeadlockManager::configure(std::size_t processCount, std::size_t resourceCount,
                                std::string& error) {
    if (processCount == 0 || resourceCount == 0 || processCount > 100 || resourceCount > 100) {
        error = "process and resource counts must be between 1 and 100";
        return false;
    }
    available_.assign(resourceCount, 0);
    allocation_.assign(processCount, std::vector<int>(resourceCount, 0));
    maximum_.assign(processCount, std::vector<int>(resourceCount, 0));
    error.clear();
    return true;
}

bool DeadlockManager::validateVector(const std::vector<int>& values,
                                     std::string& error) const {
    if (values.size() != resourceCount()) {
        error = "resource vector has the wrong number of values";
        return false;
    }
    if (std::any_of(values.begin(), values.end(), [](int value) { return value < 0; })) {
        error = "resource values cannot be negative";
        return false;
    }
    return true;
}

bool DeadlockManager::setAvailable(const std::vector<int>& available,
                                   std::string& error) {
    if (!validateVector(available, error)) return false;
    available_ = available;
    error.clear();
    return true;
}

bool DeadlockManager::setAllocation(std::size_t process,
                                    const std::vector<int>& values,
                                    std::string& error) {
    if (process >= processCount()) {
        error = "process index is out of range";
        return false;
    }
    if (!validateVector(values, error)) return false;
    for (std::size_t r = 0; r < resourceCount(); ++r) {
        if (maximum_[process][r] != 0 && values[r] > maximum_[process][r]) {
            error = "allocation cannot exceed declared maximum";
            return false;
        }
    }
    allocation_[process] = values;
    error.clear();
    return true;
}

bool DeadlockManager::setMaximum(std::size_t process,
                                 const std::vector<int>& values,
                                 std::string& error) {
    if (process >= processCount()) {
        error = "process index is out of range";
        return false;
    }
    if (!validateVector(values, error)) return false;
    for (std::size_t r = 0; r < resourceCount(); ++r) {
        if (values[r] < allocation_[process][r]) {
            error = "maximum cannot be less than current allocation";
            return false;
        }
    }
    maximum_[process] = values;
    error.clear();
    return true;
}

std::vector<std::vector<int>> DeadlockManager::need() const {
    std::vector<std::vector<int>> result = maximum_;
    for (std::size_t p = 0; p < processCount(); ++p) {
        for (std::size_t r = 0; r < resourceCount(); ++r) {
            result[p][r] -= allocation_[p][r];
        }
    }
    return result;
}

SafetyResult DeadlockManager::checkSafety() const {
    const auto required = need();
    std::vector<int> work = available_;
    std::vector<bool> finished(processCount(), false);
    SafetyResult result;
    bool progress = true;
    while (result.sequence.size() < processCount() && progress) {
        progress = false;
        for (std::size_t p = 0; p < processCount(); ++p) {
            if (finished[p]) continue;
            bool canRun = true;
            for (std::size_t r = 0; r < resourceCount(); ++r) {
                if (required[p][r] > work[r]) {
                    canRun = false;
                    break;
                }
            }
            if (!canRun) continue;
            for (std::size_t r = 0; r < resourceCount(); ++r) {
                work[r] += allocation_[p][r];
            }
            finished[p] = true;
            result.sequence.push_back(static_cast<int>(p));
            progress = true;
        }
    }
    result.safe = result.sequence.size() == processCount();
    return result;
}

bool DeadlockManager::requestResources(std::size_t process,
                                       const std::vector<int>& request,
                                       std::string& error) {
    if (process >= processCount()) {
        error = "process index is out of range";
        return false;
    }
    if (!validateVector(request, error)) return false;
    const auto required = need();
    for (std::size_t r = 0; r < resourceCount(); ++r) {
        if (request[r] > required[process][r]) {
            error = "request exceeds the process maximum claim";
            return false;
        }
        if (request[r] > available_[r]) {
            error = "requested resources are not currently available";
            return false;
        }
    }
    for (std::size_t r = 0; r < resourceCount(); ++r) {
        available_[r] -= request[r];
        allocation_[process][r] += request[r];
    }
    if (!checkSafety().safe) {
        for (std::size_t r = 0; r < resourceCount(); ++r) {
            available_[r] += request[r];
            allocation_[process][r] -= request[r];
        }
        error = "request denied: it would leave the system unsafe";
        return false;
    }
    error.clear();
    return true;
}

bool DeadlockManager::releaseResources(std::size_t process,
                                       const std::vector<int>& release,
                                       std::string& error) {
    if (process >= processCount()) {
        error = "process index is out of range";
        return false;
    }
    if (!validateVector(release, error)) return false;
    for (std::size_t r = 0; r < resourceCount(); ++r) {
        if (release[r] > allocation_[process][r]) {
            error = "cannot release more than the process owns";
            return false;
        }
    }
    for (std::size_t r = 0; r < resourceCount(); ++r) {
        allocation_[process][r] -= release[r];
        available_[r] += release[r];
    }
    error.clear();
    return true;
}

void DeadlockManager::loadSafeDemo() {
    available_ = {3, 3, 2};
    allocation_ = {{0, 1, 0}, {2, 0, 0}, {3, 0, 2}, {2, 1, 1}, {0, 0, 2}};
    maximum_ = {{7, 5, 3}, {3, 2, 2}, {9, 0, 2}, {2, 2, 2}, {4, 3, 3}};
}

void DeadlockManager::loadUnsafeDemo() {
    available_ = {0};
    allocation_ = {{1}, {1}};
    maximum_ = {{2}, {2}};
}

std::size_t DeadlockManager::processCount() const noexcept { return allocation_.size(); }
std::size_t DeadlockManager::resourceCount() const noexcept { return available_.size(); }
const std::vector<int>& DeadlockManager::available() const noexcept { return available_; }
const std::vector<std::vector<int>>& DeadlockManager::allocation() const noexcept {
    return allocation_;
}
const std::vector<std::vector<int>>& DeadlockManager::maximum() const noexcept {
    return maximum_;
}

} // namespace minios
