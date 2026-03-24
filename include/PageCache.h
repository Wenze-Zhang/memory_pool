#pragma once
#include "Common.h"
#include <map>
#include <mutex>

namespace Kama_memoryPool
{

class PageCache
{
public:
    static const size_t PAGE_SIZE = 4096; // 4K page size

    static PageCache& getInstance()
    {
        static PageCache instance;
        return instance;
    }

    // Allocate a span of specified pages
    void* allocateSpan(size_t numPages);

    // Deallocate a span
    void deallocateSpan(void* ptr, size_t numPages);

private:
    PageCache() = default;

    // Request memory from the system
    void* systemAlloc(size_t numPages);
private:
    struct Span
    {
        void*  pageAddr; // Page start address
        size_t numPages; // Number of pages
        Span*  next;     // Linked list pointer
    };

    // Manage free spans by page count, each page count maps to a Span linked list
    std::map<size_t, Span*> freeSpans_;
    // Page address to span mapping, used for reclamation
    std::map<void*, Span*> spanMap_;
    std::mutex mutex_;
};

} // namespace memoryPool
