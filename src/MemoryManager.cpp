#include "MemoryManager.h"

#include <algorithm>
#include <limits>

namespace minios {

MemoryManager::MemoryManager(std::size_t totalBytes) : totalBytes_(totalBytes) {
    if (totalBytes_ > 0) blocks_.push_back({0, totalBytes_, std::nullopt});
}

bool MemoryManager::allocate(int pid, std::size_t bytes, AllocationStrategy strategy,
                             std::string& error) {
    if (pid <= 0 || bytes == 0) {
        error = "PID and allocation size must be positive";
        return false;
    }
    if (isAllocated(pid)) {
        error = "process already owns a memory block";
        return false;
    }

    std::optional<std::size_t> chosen;
    for (std::size_t i = 0; i < blocks_.size(); ++i) {
        if (blocks_[i].pid || blocks_[i].size < bytes) continue;
        if (!chosen) {
            chosen = i;
        } else if (strategy == AllocationStrategy::BestFit &&
                   blocks_[i].size < blocks_[*chosen].size) {
            chosen = i;
        } else if (strategy == AllocationStrategy::WorstFit &&
                   blocks_[i].size > blocks_[*chosen].size) {
            chosen = i;
        }
        if (strategy == AllocationStrategy::FirstFit) break;
    }
    if (!chosen) {
        error = availableMemory() >= bytes
                    ? "allocation failed because free memory is fragmented"
                    : "insufficient available memory";
        return false;
    }

    const std::size_t index = *chosen;
    const MemoryBlock original = blocks_[index];
    blocks_[index] = {original.start, bytes, pid};
    if (original.size > bytes) {
        blocks_.insert(blocks_.begin() + static_cast<std::ptrdiff_t>(index + 1),
                       {original.start + bytes, original.size - bytes, std::nullopt});
    }
    error.clear();
    return true;
}

bool MemoryManager::deallocate(int pid, std::string& error) {
    const auto it = std::find_if(blocks_.begin(), blocks_.end(), [pid](const MemoryBlock& b) {
        return b.pid && *b.pid == pid;
    });
    if (it == blocks_.end()) {
        error = "no memory allocation exists for that PID";
        return false;
    }
    it->pid.reset();
    coalesce();
    error.clear();
    return true;
}

bool MemoryManager::isAllocated(int pid) const {
    return std::any_of(blocks_.begin(), blocks_.end(), [pid](const MemoryBlock& b) {
        return b.pid && *b.pid == pid;
    });
}

std::size_t MemoryManager::totalMemory() const noexcept { return totalBytes_; }

std::size_t MemoryManager::usedMemory() const noexcept {
    std::size_t used = 0;
    for (const MemoryBlock& block : blocks_) if (block.pid) used += block.size;
    return used;
}

std::size_t MemoryManager::availableMemory() const noexcept {
    return totalBytes_ - usedMemory();
}

std::size_t MemoryManager::externalFragmentation() const noexcept {
    std::size_t largest = 0;
    for (const MemoryBlock& block : blocks_) {
        if (!block.pid) largest = std::max(largest, block.size);
    }
    return availableMemory() - largest;
}

const std::vector<MemoryBlock>& MemoryManager::blocks() const noexcept { return blocks_; }

void MemoryManager::coalesce() {
    for (std::size_t i = 0; i + 1 < blocks_.size();) {
        if (!blocks_[i].pid && !blocks_[i + 1].pid) {
            blocks_[i].size += blocks_[i + 1].size;
            blocks_.erase(blocks_.begin() + static_cast<std::ptrdiff_t>(i + 1));
        } else {
            ++i;
        }
    }
}

} // namespace minios
