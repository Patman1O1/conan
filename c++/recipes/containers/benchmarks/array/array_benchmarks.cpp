// ISO C Includes
#include <cstddef>
#include <cstdint>

// ISO C++ Includes
#include <algorithm>
#include <array>
#include <numeric>
#include <random>

// Google Benchmark Includes
#include <benchmark/benchmark.h>

// Local Includes
#include <containers/array.hpp>

// Compares `array` with `std::array`, the closest type in the standard
// library. Compare the lines that differ only in the container.
namespace containers::array_benchmarks {
    namespace {
        // ── Helpers ─────────────────────────────────────────────────────────
        // Reports the time per element.
        template<typename Container>
        void count_elements(benchmark::State& state, const Container& values) {
            state.SetItemsProcessed(
                state.iterations() * static_cast<std::int64_t>(values.size())
            );
        }

        // An array holding 0, 1, 2 and so on.
        template<typename Container>
        [[nodiscard]]
        auto numbered() -> Container {
            Container values{};
            std::iota(values.begin(), values.end(), 0);
            return values;
        }

        // ── Benchmarks ──────────────────────────────────────────────────────
        template<typename Container>
        void fill(benchmark::State& state) {
            Container values = numbered<Container>();
            int value = 0;
            for (auto _ : state) {
                values.fill(++value);
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_elements(state, values);
        }

        template<typename Container>
        void iterate(benchmark::State& state) {
            Container values = numbered<Container>();
            for (auto _ : state) {
                benchmark::DoNotOptimize(values);
                std::int64_t sum = 0;
                for (const int value : values) {
                    sum += value;
                }
                benchmark::DoNotOptimize(sum);
            }
            count_elements(state, values);
        }

        // Reads every element through `operator[]`.
        template<typename Container>
        void index(benchmark::State& state) {
            Container values = numbered<Container>();
            for (auto _ : state) {
                benchmark::DoNotOptimize(values);
                std::int64_t sum = 0;
                for (std::size_t i = 0; i < values.size(); ++i) {
                    sum += values[i];
                }
                benchmark::DoNotOptimize(sum);
            }
            count_elements(state, values);
        }

        template<typename Container>
        void copy(benchmark::State& state) {
            Container values = numbered<Container>();
            for (auto _ : state) {
                benchmark::DoNotOptimize(values);
                Container copied(values);
                benchmark::DoNotOptimize(copied);
                benchmark::ClobberMemory();
            }
            count_elements(state, values);
        }

        // Compares two equal arrays, which has to look at every element.
        template<typename Container>
        void compare(benchmark::State& state) {
            Container values = numbered<Container>();
            Container others = values;
            for (auto _ : state) {
                benchmark::DoNotOptimize(values);
                benchmark::DoNotOptimize(others);
                bool equal = values == others;
                benchmark::DoNotOptimize(equal);
            }
            count_elements(state, values);
        }

        template<typename Container>
        void swap(benchmark::State& state) {
            Container values = numbered<Container>();
            Container others = values;
            for (auto _ : state) {
                values.swap(others);
                benchmark::DoNotOptimize(values);
                benchmark::DoNotOptimize(others);
                benchmark::ClobberMemory();
            }
            count_elements(state, values);
        }

        // Copies in the shuffled elements, and sorts them.
        template<typename Container>
        void sort(benchmark::State& state) {
            Container values = numbered<Container>();
            Container source = values;
            std::ranges::shuffle(source, std::mt19937_64(42));
            for (auto _ : state) {
                values = source;
                std::ranges::sort(values);
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_elements(state, values);
        }
    } // namespace

    // ── Registration ────────────────────────────────────────────────────────
    BENCHMARK(fill<array<int, 64>>);
    BENCHMARK(fill<std::array<int, 64>>);
    BENCHMARK(fill<array<int, 4096>>);
    BENCHMARK(fill<std::array<int, 4096>>);

    BENCHMARK(iterate<array<int, 64>>);
    BENCHMARK(iterate<std::array<int, 64>>);
    BENCHMARK(iterate<array<int, 4096>>);
    BENCHMARK(iterate<std::array<int, 4096>>);

    BENCHMARK(index<array<int, 64>>);
    BENCHMARK(index<std::array<int, 64>>);
    BENCHMARK(index<array<int, 4096>>);
    BENCHMARK(index<std::array<int, 4096>>);

    BENCHMARK(copy<array<int, 64>>);
    BENCHMARK(copy<std::array<int, 64>>);
    BENCHMARK(copy<array<int, 4096>>);
    BENCHMARK(copy<std::array<int, 4096>>);

    BENCHMARK(compare<array<int, 64>>);
    BENCHMARK(compare<std::array<int, 64>>);
    BENCHMARK(compare<array<int, 4096>>);
    BENCHMARK(compare<std::array<int, 4096>>);

    BENCHMARK(swap<array<int, 64>>);
    BENCHMARK(swap<std::array<int, 64>>);
    BENCHMARK(swap<array<int, 4096>>);
    BENCHMARK(swap<std::array<int, 4096>>);

    BENCHMARK(sort<array<int, 64>>);
    BENCHMARK(sort<std::array<int, 64>>);
    BENCHMARK(sort<array<int, 4096>>);
    BENCHMARK(sort<std::array<int, 4096>>);
} // namespace containers::array_benchmarks

// ── Main ────────────────────────────────────────────────────────────────────
BENCHMARK_MAIN();
