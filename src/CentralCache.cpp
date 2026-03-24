#include "../include/CentralCache.h"
#include "../include/PageCache.h"
#include <cassert>
#include <thread>

namespace Kama_memoryPool
{

// Span size fetched from PageCache each time (in pages)
static const size_t SPAN_PAGES = 8;

void* CentralCache::fetchRange(size_t index, size_t &batchNum)
{
    // Index check: if index >= FREE_LIST_SIZE, the request is too large and should go to the system
    if (index >= FREE_LIST_SIZE || batchNum == 0)
        return nullptr;

    // Spin lock protection
    while (locks_[index].test_and_set(std::memory_order_acquire))
    {
        std::this_thread::yield(); // Yield to avoid busy-waiting and excessive CPU usage
    }

    void* result = nullptr;
    try
    {
        // Try to fetch blocks from central cache
        result = centralFreeList_[index].load(std::memory_order_relaxed);

        if (!result)
        {
            // If central cache is empty, fetch new blocks from page cache
            size_t size = (index + 1) * ALIGNMENT;
            result = fetchFromPageCache(size);

            if (!result)
            {
                locks_[index].clear(std::memory_order_release);
                return nullptr;
            }

            // Split the block from PageCache into smaller blocks
            char* start = static_cast<char*>(result);
            size_t totalBlocks = (SPAN_PAGES * PageCache::PAGE_SIZE) / size;
            size_t allocBlocks = std::min(batchNum, totalBlocks);

            // Build the block linked list to return to ThreadCache
            if (allocBlocks > 1)
            {
                // Ensure at least two blocks before building the list
                // Build linked list
                for (size_t i = 1; i < allocBlocks; ++i)
                {
                    void* current = start + (i - 1) * size;
                    void* next = start + i * size;
                    *reinterpret_cast<void**>(current) = next;
                }
                *reinterpret_cast<void**>(start + (allocBlocks - 1) * size) = nullptr;
            }

            // Build the linked list to keep in CentralCache
            if (totalBlocks > allocBlocks)
            {
                void* remainStart = start + allocBlocks * size;
                for (size_t i = allocBlocks + 1; i < totalBlocks; ++i)
                {
                    void* current = start + (i - 1) * size;
                    void* next = start + i * size;
                    *reinterpret_cast<void**>(current) = next;
                }
                *reinterpret_cast<void**>(start + (totalBlocks - 1) * size) = nullptr;

                centralFreeList_[index].store(remainStart, std::memory_order_release);
            }
        }
        else // If central cache has blocks of the corresponding size
        {
            // Fetch the specified number of blocks from the existing list
            void* current = result;
            void* prev = nullptr;
            size_t count = 0;

            while (current && count < batchNum)
            {
                prev = current;
                current = *reinterpret_cast<void**>(current);
                count++;
            }
            batchNum =count;
            if (prev) // Needed when the list has more blocks than batchNum
            {
                *reinterpret_cast<void**>(prev) = nullptr;
            }

            centralFreeList_[index].store(current, std::memory_order_release);
        }
    }
    catch (...)
    {
        locks_[index].clear(std::memory_order_release);
        throw;
    }

    // Release lock
    locks_[index].clear(std::memory_order_release);
    return result;
}

void CentralCache::returnRange(void* start, size_t size, size_t index)
{
    // If index >= FREE_LIST_SIZE, the memory is too large and should be returned to the system
    if (!start || index >= FREE_LIST_SIZE)
        return;

    while (locks_[index].test_and_set(std::memory_order_acquire))
    {
        std::this_thread::yield();
    }

    try
    {
        // Find the last node of the list to return
        void* end = start;
        size_t count = 1;
        while (*reinterpret_cast<void**>(end) != nullptr && count < size) {
            end = *reinterpret_cast<void**>(end);
            count++;
        }

        // Prepend the returned list to the central cache list
        void* current = centralFreeList_[index].load(std::memory_order_relaxed);
        *reinterpret_cast<void**>(end) = current;  // Append the original list head to the tail of the returned list
        centralFreeList_[index].store(start, std::memory_order_release);  // Set the returned list head as the new list head
    }
    catch (...)
    {
        locks_[index].clear(std::memory_order_release);
        throw;
    }

    locks_[index].clear(std::memory_order_release);
}

void* CentralCache::fetchFromPageCache(size_t size)
{
    // 1. Calculate the actual number of pages needed
    size_t numPages = (size + PageCache::PAGE_SIZE - 1) / PageCache::PAGE_SIZE;

    // 2. Decide allocation strategy based on size
    if (size <= SPAN_PAGES * PageCache::PAGE_SIZE)
    {
        // Requests <= 32KB use a fixed 8 pages
        return PageCache::getInstance().allocateSpan(SPAN_PAGES);
    }
    else
    {
        // Requests > 32KB allocate based on actual demand
        return PageCache::getInstance().allocateSpan(numPages);
    }
}

} // namespace memoryPool
