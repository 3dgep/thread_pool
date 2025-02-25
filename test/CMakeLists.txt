cmake_minimum_required(VERSION 3.10...3.31)

enable_testing()

include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY  https://github.com/google/googletest.git
    GIT_TAG v1.15.2
)
FetchContent_MakeAvailable(googletest)

add_executable(thread_pool_tests thread_pool_tests.cpp parallel_accumulate.hpp quicksort.hpp)
target_link_libraries(thread_pool_tests PRIVATE thread_pool GTest::gtest_main)
set_target_properties( thread_pool_tests PROPERTIES FOLDER test )

include(GoogleTest)
gtest_discover_tests(thread_pool_tests)

set( gtest_targets
	gmock
	gmock_main
	gtest
	gtest_main
)

foreach( gtest_target ${gtest_targets} )
	if( TARGET ${gtest_target} )
		set_target_properties( ${gtest_target} PROPERTIES FOLDER gtest )
	endif()
endforeach()

