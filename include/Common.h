#pragma once
#include <cstddef>
#include <atomic>
#include <array>

namespace Kama_memoryPool
{
// Alignment and size definitions
constexpr size_t ALIGNMENT = 8;
constexpr size_t MAX_BYTES = 256 * 1024; // 256KB
constexpr size_t FREE_LIST_SIZE = MAX_BYTES / ALIGNMENT; // ALIGNMENT equals the size of a void* pointer

// Memory block header
struct BlockHeader
{
    size_t size; // Block size
    bool   inUse; // In-use flag
    BlockHeader* next; // Pointer to next block
};

// Size class management
class SizeClass
{
public:
    static size_t roundUp(size_t bytes)
    {
        return (bytes + ALIGNMENT - 1) & ~(ALIGNMENT - 1);
    }

    static size_t getIndex(size_t bytes)
    {
        // Ensure bytes is at least ALIGNMENT
        bytes = std::max(bytes, ALIGNMENT);
        // Round up then subtract 1
        return (bytes + ALIGNMENT - 1) / ALIGNMENT - 1;
    }
};

} // namespace memoryPool
