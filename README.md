# Memory Pool (高性能内存池)

一个基于 C++17 实现的高性能多线程内存池，采用三级缓存架构设计。

## 架构设计

本项目采用 **ThreadCache → CentralCache → PageCache** 三级缓存架构：

- **ThreadCache（线程缓存）**：每个线程独有的本地缓存，通过 `thread_local` 实现无锁的快速分配与释放。
- **CentralCache（中心缓存）**：所有线程共享的中心缓存，使用自旋锁保护，负责在各线程间均衡内存。
- **PageCache（页缓存）**：以页为单位管理大块内存，通过 `mmap` 向操作系统申请内存，支持 Span 的分割与合并。

## 核心特性

- 线程本地缓存，减少锁竞争
- 按大小分类的自由链表管理（8 字节对齐，最大支持 256KB）
- 批量内存分配与回收，减少与中心缓存的交互
- 大对象直接走系统 `malloc/free`
- 空闲 Span 合并，减少内存碎片

## 项目结构

```
memory_pool/
├── CMakeLists.txt           # 构建配置
├── include/
│   ├── Common.h             # 公共定义（对齐、大小类等）
│   ├── MemoryPool.h         # 内存池统一接口
│   ├── ThreadCache.h        # 线程本地缓存
│   ├── CentralCache.h       # 中心缓存
│   └── PageCache.h          # 页缓存
├── src/
│   ├── ThreadCache.cpp      # 线程缓存实现
│   ├── CentralCache.cpp     # 中心缓存实现
│   └── PageCache.cpp        # 页缓存实现
└── tests/
    ├── UnitTest.cpp          # 单元测试
    └── PerformanceTest.cpp   # 性能对比测试
```

## 编译与运行

### 环境要求

- CMake >= 3.10
- 支持 C++17 的编译器（GCC 7+ / Clang 5+）
- Linux 系统（使用了 `mmap`）

### 编译

```bash
mkdir -p build && cd build
cmake ..
make
```

### 运行测试

```bash
# 单元测试
./build/unit_test

# 性能测试
./build/perf_test
```

## 使用示例

```cpp
#include "MemoryPool.h"

using namespace Kama_memoryPool;

// 分配内存
void* ptr = MemoryPool::allocate(128);

// 使用内存...

// 释放内存
MemoryPool::deallocate(ptr, 128);
```
