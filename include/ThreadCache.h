#pragma once
#include "Common.h"

namespace Kama_memoryPool
{

// Thread-local cache
class ThreadCache
{
public:
    static ThreadCache* getInstance()
    {
        static thread_local ThreadCache instance;
        return &instance;
    }

    void* allocate(size_t size);
    void deallocate(void* ptr, size_t size);
private:
    ThreadCache() = default;
    // Fetch memory from central cache
    void* fetchFromCentralCache(size_t index);
    // Return memory to central cache
    void returnToCentralCache(void* start, size_t size);
    // Calculate batch size for fetching memory blocks
    size_t getBatchNum(size_t size);
    // Determine whether to return memory to central cache
    bool shouldReturnToCentralCache(size_t index);
private:
    // Per-thread free list array
    std::array<void*, FREE_LIST_SIZE> freeList_;
    std::array<size_t, FREE_LIST_SIZE> freeListSize_; // Free list size counters
};

} // namespace memoryPool
