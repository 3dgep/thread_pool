cmake_minimum_required(VERSION 3.10...3.31)

option( THREAD_POOL_TESTS "Enable tests for the thread pool library." OFF)
option( THREAD_POOL_PERF "Enable performance tests for the thread pool library." OFF)

# Set the project name
project(thread_pool)

set( INC
	inc/interruptible_thread.hpp
	inc/thread_pool.hpp
	inc/thread_safe_queue.hpp
)

set( SRC
	src/thread_pool.cpp
	src/interruptible_thread.cpp
)

add_library( thread_pool ${INC} ${SRC} .clang-format )
target_include_directories( thread_pool PUBLIC inc/ )


if( THREAD_POOL_TESTS )
    add_subdirectory(test)
endif( THREAD_POOL_TESTS )

if( THREAD_POOL_PERF )
	add_subdirectory(perf)
endif( THREAD_POOL_PERF )