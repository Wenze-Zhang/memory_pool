cmake_minimum_required(VERSION 3.10)
project(memory_pool)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Compile options
add_compile_options(-Wall -O2)

# Find pthread library
find_package(Threads REQUIRED)

# Set directories
set(SRC_DIR ${CMAKE_SOURCE_DIR}/src)
set(INC_DIR ${CMAKE_SOURCE_DIR}/include)
set(TEST_DIR ${CMAKE_SOURCE_DIR}/tests)

# Source files
file(GLOB SOURCES "${SRC_DIR}/*.cpp")

# Add include directories
include_directories(${INC_DIR})

# Create unit test executable
add_executable(unit_test
    ${SOURCES}
    ${TEST_DIR}/UnitTest.cpp
)

# Create performance test executable
add_executable(perf_test
    ${SOURCES}
    ${TEST_DIR}/PerformanceTest.cpp
)

# Link pthread library
target_link_libraries(unit_test PRIVATE Threads::Threads)
target_link_libraries(perf_test PRIVATE Threads::Threads)

# Add test commands
add_custom_target(test
    COMMAND ./unit_test
    DEPENDS unit_test
)

add_custom_target(perf
    COMMAND ./perf_test
    DEPENDS perf_test
)
