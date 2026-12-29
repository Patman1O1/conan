// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <concepts>
#include <queue>
#include <random>
#include <string>
#include <vector>

// Google Benchmark Includes
#include <benchmark/benchmark.h>

// Local Includes
#include <containers/priority_queue.hpp>

// Compares `priority_queue` with `std::priority_queue`, the closest type in
// the standard library. Compare the lines that differ only in the container.
namespace containers::priority_queue_benchmarks {
    namespace {
        // ── Helpers ─────────────────────────────────────────────────────────
        // Element number `i`. Strings are too long to be stored inline, so each
        // one allocates.
        template<typename T>
        [[nodiscard]]
        auto make_value(const std::size_t i) -> T {
            if constexpr (std::same_as<T, std::string>) {
                return "a string too long to be inline " + std::to_string(i);
            } else {
                return static_cast<T>(i);
            }
        }

        // `count` different values in a random order that is the same on every
        // run. They are the even numbers, or the odd ones if `first` is 1, so
        // that the values from one call can be looked up without being found.
        template<typename T>
        [[nodiscard]]
        auto shuffled(
            const std::size_t count,
            const std::size_t first = 0
        ) -> std::vector<T> {
            std::vector<T> values;
            values.reserve(count);
            for (std::size_t i = 0; i < count; ++i) {
                values.push_back(make_value<T>(first + 2 * i));
            }
            std::ranges::shuffle(values, std::mt19937_64(42 + first));
            return values;
        }

        [[nodiscard]]
        auto size_of(const benchmark::State& state) -> std::size_t {
            return static_cast<std::size_t>(state.range(0));
        }

        // As many elements for a `Container` as the benchmark asks for,
        // shuffled.
        template<typename Container>
        [[nodiscard]]
        auto elements_for(
            const benchmark::State& state,
            const std::size_t first = 0
        ) -> std::vector<typename Container::value_type> {
            using value_type = typename Container::value_type;
            return shuffled<value_type>(size_of(state), first);
        }

        // Reports the time per element, for benchmarks that handle every
        // element in each iteration.
        void count_items(benchmark::State& state) {
            state.SetItemsProcessed(state.iterations() * state.range(0));
        }

        // ── Benchmarks ──────────────────────────────────────────────────────
        // Pushes shuffled elements onto an empty heap, and destroys it.
        template<typename Container>
        void push(benchmark::State& state) {
            const auto pool = elements_for<Container>(state);
            for (auto _ : state) {
                Container values;
                for (const auto& value : pool) {
                    values.push(value);
                }
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        // Like `push`, but each element is the new top, so it moves all the way
        // up.
        template<typename Container>
        void push_ascending(benchmark::State& state) {
            auto pool = elements_for<Container>(state);
            std::ranges::sort(pool);
            for (auto _ : state) {
                Container values;
                for (const auto& value : pool) {
                    values.push(value);
                }
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        // Builds a heap from all the elements at once.
        template<typename Container>
        void from_range(benchmark::State& state) {
            const auto pool = elements_for<Container>(state);
            for (auto _ : state) {
                Container values(pool.begin(), pool.end());
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        // Pops every element.
        template<typename Container>
        void pop(benchmark::State& state) {
            const auto pool = elements_for<Container>(state);
            const Container source(pool.begin(), pool.end());
            for (auto _ : state) {
                state.PauseTiming();
                Container values(source);
                state.ResumeTiming();
                while (!values.empty()) {
                    values.pop();
                }
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        // Pushes one element and pops one, at a steady size.
        template<typename Container>
        void push_pop(benchmark::State& state) {
            const auto pool = elements_for<Container>(state);
            Container values(pool.begin(), pool.end());
            std::size_t i = 0;
            for (auto _ : state) {
                values.push(pool[i]);
                values.pop();
                i = i + 1 == pool.size() ? 0 : i + 1;
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
        }
    } // namespace

    // ── Registration ────────────────────────────────────────────────────────
    BENCHMARK(push<priority_queue<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(push<std::priority_queue<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(push_ascending<priority_queue<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(push_ascending<std::priority_queue<int>>)
        ->Arg(1024)
        ->Arg(65536);

    BENCHMARK(from_range<priority_queue<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(from_range<std::priority_queue<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(pop<priority_queue<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(pop<std::priority_queue<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(push_pop<priority_queue<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(push_pop<std::priority_queue<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(push<priority_queue<std::string>>)->Arg(1024)->Arg(65536);
    BENCHMARK(push<std::priority_queue<std::string>>)
        ->Arg(1024)
        ->Arg(65536);

    BENCHMARK(pop<priority_queue<std::string>>)->Arg(1024)->Arg(65536);
    BENCHMARK(pop<std::priority_queue<std::string>>)
        ->Arg(1024)
        ->Arg(65536);
} // namespace containers::priority_queue_benchmarks
