#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace minios {

enum class AllocationStrategy { FirstFit, BestFit, WorstFit };

struct MemoryBlock {
    std::size_t start{};
    std::size_t size{};
    std::optional<int> pid;
};

class MemoryManager {
public:
    explicit MemoryManager(std::size_t totalBytes = 1024);
    bool allocate(int pid, std::size_t bytes, AllocationStrategy strategy,
                  std::string& error);
    bool deallocate(int pid, std::string& error);
    bool isAllocated(int pid) const;
    std::size_t totalMemory() const noexcept;
    std::size_t usedMemory() const noexcept;
    std::size_t availableMemory() const noexcept;
    std::size_t externalFragmentation() const noexcept;
    const std::vector<MemoryBlock>& blocks() const noexcept;

private:
    void coalesce();
    std::size_t totalBytes_;
    std::vector<MemoryBlock> blocks_;
};

} // namespace minios

