#pragma once
#include "Common.h"
#include <mutex>

namespace Kama_memoryPool
{

class CentralCache
{
public:
    static CentralCache& getInstance()
    {
        static CentralCache instance;
        return instance;
    }

    void* fetchRange(size_t index, size_t &batchNum);
    void returnRange(void* start, size_t size, size_t bytes);

private:
    // Initialize all atomic pointers to nullptr
    CentralCache()
    {
        for (auto& ptr : centralFreeList_)
        {
            ptr.store(nullptr, std::memory_order_relaxed);
        }
        // Initialize all locks
        for (auto& lock : locks_)
        {
            lock.clear();
        }
    }
    // Fetch memory from page cache
    void* fetchFromPageCache(size_t size);

private:
    // Central cache free lists
    std::array<std::atomic<void*>, FREE_LIST_SIZE> centralFreeList_;

    // Spin locks for synchronization
    std::array<std::atomic_flag, FREE_LIST_SIZE> locks_;
};

} // namespace memoryPool
