# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build & Test Commands

```bash
# Full build (from project root)
mkdir -p build && cd build && cmake .. && make -j$(nproc)

# Rebuild after changes (from build/)
make -j$(nproc)

# Run unit tests
./build/unit_test

# Run performance benchmarks
./build/perf_test
```

Requires CMake >= 3.10, C++17 compiler, Linux (uses `mmap`).

## Architecture

Three-tier memory pool: **ThreadCache → CentralCache → PageCache**

- **ThreadCache** (`include/ThreadCache.h`, `src/ThreadCache.cpp`): Per-thread cache using `thread_local`. Lock-free allocation from per-size-class free lists. Falls back to CentralCache when empty; returns excess blocks when a free list exceeds 64 entries.

- **CentralCache** (`include/CentralCache.h`, `src/CentralCache.cpp`): Singleton shared across threads. Uses per-index `atomic_flag` spin locks (not mutexes). Fetches 8-page spans from PageCache, splits them into blocks, and distributes to ThreadCaches.

- **PageCache** (`include/PageCache.h`, `src/PageCache.cpp`): Singleton managing page-level allocation via `mmap`. Maintains a `map<size_t, Span*>` of free spans keyed by page count. Supports span splitting and adjacent-span merging on deallocation.

- **Common** (`include/Common.h`): Defines alignment (8 bytes), max managed size (256KB), `SizeClass` for index/rounding calculations.

- **MemoryPool** (`include/MemoryPool.h`): Thin static facade — `allocate(size)` / `deallocate(ptr, size)`. Delegates to ThreadCache.

**Key design decisions:**
- Objects > 256KB bypass the pool entirely (direct `malloc`/`free`)
- All managed allocations are 8-byte aligned; free list index = `ceil(size/8) - 1`
- CentralCache fetches fixed 8-page (32KB) spans for small requests
- Callers must pass the original `size` to `deallocate` — there is no stored per-allocation metadata
