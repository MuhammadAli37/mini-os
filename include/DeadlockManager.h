#pragma once

#include <string>
#include <vector>

namespace minios {

struct SafetyResult {
    bool safe{};
    std::vector<int> sequence;
};

class DeadlockManager {
public:
    DeadlockManager();
    bool configure(std::size_t processCount, std::size_t resourceCount,
                   std::string& error);
    bool setAvailable(const std::vector<int>& available, std::string& error);
    bool setAllocation(std::size_t process, const std::vector<int>& values,
                       std::string& error);
    bool setMaximum(std::size_t process, const std::vector<int>& values,
                    std::string& error);
    SafetyResult checkSafety() const;
    bool requestResources(std::size_t process, const std::vector<int>& request,
                          std::string& error);
    bool releaseResources(std::size_t process, const std::vector<int>& release,
                          std::string& error);
    void loadSafeDemo();
    void loadUnsafeDemo();
    std::size_t processCount() const noexcept;
    std::size_t resourceCount() const noexcept;
    const std::vector<int>& available() const noexcept;
    const std::vector<std::vector<int>>& allocation() const noexcept;
    const std::vector<std::vector<int>>& maximum() const noexcept;
    std::vector<std::vector<int>> need() const;

private:
    bool validateVector(const std::vector<int>& values, std::string& error) const;
    std::vector<int> available_;
    std::vector<std::vector<int>> allocation_;
    std::vector<std::vector<int>> maximum_;
};

} // namespace minios

