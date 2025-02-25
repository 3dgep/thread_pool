cmake_minimum_required(VERSION 3.23.0) # The version of CMake used when creating this project.

include(FetchContent)

set(BENCHMARK_ENABLE_TESTING OFF)
set(BENCHMARK_ENABLE_GTEST_TESTS OFF)
set(BENCHMARK_ENABLE_INSTALL OFF)
set(BENCHMARK_INSTALL_DOCS OFF)

FetchContent_Declare(
  benchmark
  GIT_REPOSITORY https://github.com/google/benchmark.git
  GIT_TAG        v1.9.1
)
FetchContent_MakeAvailable(benchmark)

set( SRC
	thread_pool_perf.cpp
)

add_executable( thread_pool_perf ${SRC} )

target_link_libraries( thread_pool_perf PRIVATE thread_pool benchmark::benchmark )

set_target_properties(
    thread_pool_perf
    PROPERTIES 
		FOLDER perf
		CXX_STANDARD 17
)
 
set( benchmark_targets
	benchmark
	benchmark_main
)

foreach( benchmark_target ${benchmark_targets} )
	if( TARGET ${benchmark_target} )
		set_target_properties( ${benchmark_target} PROPERTIES FOLDER benchmark )
	endif()
endforeach()

