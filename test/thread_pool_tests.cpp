#include "parallel_accumulate.hpp"
#include "quicksort.hpp"
#include <gtest/gtest.h>

using namespace thread_pool;

TEST( parallel_accumulate, accumulate )
{
    constexpr int    size = 100000;
    std::vector<int> v( size, 1 );

    auto result = parallel_accumulate( v.begin(), v.end(), 0 );

    EXPECT_EQ( result, size );
}

TEST( parallel_quicksort, unsorted )
{
    std::list<int> unsorted_list = { 5, 3, 8, 6, 2, 7, 4, 1 };

    auto sorted_list = parallel_quicksort( unsorted_list );

    // Verify the list is sorted
    EXPECT_TRUE( std::is_sorted( sorted_list.begin(), sorted_list.end() ) );
}

TEST( parallel_quicksort, sorted )
{
    // Test with an already sorted list
    std::list<int> sorted_input = { 1, 2, 3, 4, 5, 6, 7, 8 };

    auto sorted_list = parallel_quicksort( sorted_input );

    // Verify the list remains sorted
    EXPECT_TRUE( std::is_sorted( sorted_list.begin(), sorted_list.end() ) );
}

TEST( parallel_quicksort, duplicates )
{
    // Test with a list that contains duplicates
    std::list<int> duplicate_input = { 5, 3, 8, 6, 2, 7, 4, 1, 5, 3, 8, 6, 2, 7, 4, 1 };

    auto           sorted_list     = parallel_quicksort( duplicate_input );

    // Verify the list is sorted
    EXPECT_TRUE( std::is_sorted( sorted_list.begin(), sorted_list.end() ) );
}

TEST(parallel_quicksort, empty)
{
    // Test with an empty list
    std::list<int> empty_input;
    auto           sorted_list = parallel_quicksort( empty_input );

    // Verify the list is empty
    EXPECT_TRUE( sorted_list.empty() );
}
