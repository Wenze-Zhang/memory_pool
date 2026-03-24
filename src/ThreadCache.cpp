#include "../include/ThreadCache.h"
#include "../include/CentralCache.h"
#include <cstdlib>

namespace Kama_memoryPool
{

void* ThreadCache::allocate(size_t size)
{
    // Handle zero-size allocation request
    if (size == 0)
    {
        size = ALIGNMENT; // Allocate at least one alignment size
    }

    if (size > MAX_BYTES)
    {
        // Large objects allocated directly from the system
        return malloc(size);
    }

    size_t index = SizeClass::getIndex(size);

    // Update free list size
    freeListSize_[index]--;

    // Check thread-local free list
    // If freeList_[index] is not null, there are available blocks in the list
    if (void* ptr = freeList_[index])
    {
        freeList_[index] = *reinterpret_cast<void**>(ptr); // Get the next block address from the current block
        return ptr;
    }

    // If thread-local free list is empty, fetch a batch from central cache
    return fetchFromCentralCache(index);
}

void ThreadCache::deallocate(void* ptr, size_t size)
{
    if (size > MAX_BYTES)
    {
        free(ptr);
        return;
    }

    size_t index = SizeClass::getIndex(size);

    // Insert into thread-local free list
    *reinterpret_cast<void**>(ptr) = freeList_[index];
    freeList_[index] = ptr;

     // Update free list size
    freeListSize_[index]++; // Increment the free list size for this size class

    // Check if memory should be returned to central cache
    if (shouldReturnToCentralCache(index))
    {
        returnToCentralCache(freeList_[index], size);
    }
}

// Determine whether to return memory to central cache
bool ThreadCache::shouldReturnToCentralCache(size_t index)
{
    // Set threshold: return when free list size exceeds a certain count
    size_t threshold = 64; // e.g., 64 blocks
    return (freeListSize_[index] > threshold);
}

void* ThreadCache::fetchFromCentralCache(size_t index)
{
    size_t size = (index + 1) * ALIGNMENT;
    // Calculate batch count based on object size
    size_t batchNum = getBatchNum(size);
    // Batch fetch memory from central cache
    void* start = CentralCache::getInstance().fetchRange(index, batchNum);
    if (!start) return nullptr;

    // Update free list size
    freeListSize_[index] += batchNum-1; // Increment the free list size for this size class

    // Return one block, put the rest into thread-local free list
    void* result = start;
    if (batchNum > 1)
    {
        freeList_[index] = *reinterpret_cast<void**>(start);
    }

    return result;
}

void ThreadCache::returnToCentralCache(void* start, size_t size)
{
    // Calculate the index based on size
    size_t index = SizeClass::getIndex(size);

    // Get the aligned block size
    size_t alignedSize = SizeClass::roundUp(size);

    // Calculate the number of blocks to return
    size_t batchNum = freeListSize_[index];
    if (batchNum <= 1) return; // Don't return if only one block remains

    // Keep a portion in ThreadCache (e.g., 1/4)
    size_t keepNum = std::max(batchNum / 4, size_t(1));
    size_t returnNum = batchNum - keepNum;

    // Traverse the block linked list
    char* current = static_cast<char*>(start);
    // Find the split point using aligned size
    char* splitNode = current;
    for (size_t i = 0; i < keepNum - 1; ++i)
    {
        splitNode = reinterpret_cast<char*>(*reinterpret_cast<void**>(splitNode));
        if (splitNode == nullptr)
        {
            // If the list ends early, update the actual return count
            returnNum = batchNum - (i + 1);
            break;
        }
    }

    if (splitNode != nullptr)
    {
        // Disconnect the portion to return from the portion to keep
        void* nextNode = *reinterpret_cast<void**>(splitNode);
        *reinterpret_cast<void**>(splitNode) = nullptr; // Disconnect

        // Update ThreadCache's free list
        freeList_[index] = start;

        // Update free list size
        freeListSize_[index] = keepNum;

        // Return the remaining portion to CentralCache
        if (returnNum > 0 && nextNode != nullptr)
        {
            CentralCache::getInstance().returnRange(nextNode, returnNum * alignedSize, index);
        }
    }
}

// Calculate the batch count for fetching memory blocks
size_t ThreadCache::getBatchNum(size_t size)
{
    // Base: each batch fetch should not exceed 4KB
    constexpr size_t MAX_BATCH_SIZE = 4 * 1024; // 4KB

    // Set reasonable base batch count based on object size
    size_t baseNum;
    if (size <= 32) baseNum = 64;    // 64 * 32 = 2KB
    else if (size <= 64) baseNum = 32;  // 32 * 64 = 2KB
    else if (size <= 128) baseNum = 16; // 16 * 128 = 2KB
    else if (size <= 256) baseNum = 8;  // 8 * 256 = 2KB
    else if (size <= 512) baseNum = 4;  // 4 * 512 = 2KB
    else if (size <= 1024) baseNum = 2; // 2 * 1024 = 2KB
    else baseNum = 1;                   // Objects larger than 1024 fetch only 1 from central cache

    // Calculate maximum batch count
    size_t maxNum = std::max(size_t(1), MAX_BATCH_SIZE / size);

    // Take the minimum, but ensure at least 1
    return std::max(sizeof(1), std::min(maxNum, baseNum));
}

} // namespace memoryPool
