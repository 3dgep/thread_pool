// ReSharper disable CppClangTidyMiscUseAnonymousNamespace
#include <benchmark/benchmark.h>
#include "../test/parallel_accumulate.hpp"

using namespace thread_pool;
constexpr int size = 100000000;

static void BM_STD_Accumulate(benchmark::State& state)
{
    std::vector<int> v(state.range(0), 1);
    for (auto _ : state) {
        auto result = std::accumulate(v.begin(), v.end(), 0);
        benchmark::DoNotOptimize(result);
    }
}
BENCHMARK(BM_STD_Accumulate)->Range(100, 1000);

static void BM_ParallelAccumulate(benchmark::State& state) {

    std::vector<int> v(state.range(0), 1);
    for (auto _ : state) {
        auto result = parallel_accumulate(v.begin(), v.end(), 0);
        benchmark::DoNotOptimize(result);
    }
}
BENCHMARK(BM_ParallelAccumulate)->Range(100, 10000000);

BENCHMARK_MAIN();