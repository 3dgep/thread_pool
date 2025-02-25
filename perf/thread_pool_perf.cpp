// ReSharper disable CppClangTidyMiscUseAnonymousNamespace
#include "../test/parallel_accumulate.hpp"
#include <benchmark/benchmark.h>

#include <numeric>
#include <execution>

using namespace thread_pool;

static void BM_STD_Accumulate( benchmark::State& state )
{
    std::vector<int> v( state.range( 0 ), 1 );
    for ( auto _: state )
    {
        auto result = std::accumulate( v.begin(), v.end(), 0 );
        benchmark::DoNotOptimize( result );
    }
}
BENCHMARK( BM_STD_Accumulate )->Range( 100, 10'000'000 );

static void BM_STD_Reduce( benchmark::State& state )
{
    std::vector<int> v( state.range( 0 ), 1 );
    for ( auto _: state )
    {
        auto result = std::reduce( std::execution::par, v.begin(), v.end(), 0 );
        benchmark::DoNotOptimize( result );
    }
}
BENCHMARK( BM_STD_Reduce )->Range( 100, 10'000'000 );

static void BM_ParallelAccumulate( benchmark::State& state )
{

    std::vector<int> v( state.range( 0 ), 1 );
    for ( auto _: state )
    {
        auto result = parallel_accumulate( v.begin(), v.end(), 0 );
        benchmark::DoNotOptimize( result );
    }
}
BENCHMARK( BM_ParallelAccumulate )->Range( 100, 10'000'000 );

BENCHMARK_MAIN();