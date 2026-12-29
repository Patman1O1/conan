// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <concepts>
#include <queue>
#include <string>

// Google Benchmark Includes
#include <benchmark/benchmark.h>

// Local Includes
#include <containers/queue.hpp>

// Compares `queue` with `std::queue`, the closest type in the standard
// library. Compare the lines that differ only in the container.
namespace containers::queue_benchmarks {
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

        [[nodiscard]]
        auto size_of(const benchmark::State& state) -> std::size_t {
            return static_cast<std::size_t>(state.range(0));
        }

        // Reports the time per element, for benchmarks that handle every
        // element in each iteration.
        void count_items(benchmark::State& state) {
            state.SetItemsProcessed(state.iterations() * state.range(0));
        }

        // ── Benchmarks ──────────────────────────────────────────────────────
        // Pushes every element, and then pops them all.
        template<typename Container>
        void fill_and_drain(benchmark::State& state) {
            const std::size_t count = size_of(state);
            using value_type = typename Container::value_type;
            const value_type value = make_value<value_type>(1);
            for (auto _ : state) {
                Container values;
                for (std::size_t i = 0; i < count; ++i) {
                    values.push(value);
                }
                benchmark::DoNotOptimize(values);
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
            const std::size_t count = size_of(state);
            using value_type = typename Container::value_type;
            const value_type value = make_value<value_type>(1);
            Container values;
            for (std::size_t i = 0; i < count; ++i) {
                values.push(value);
            }
            for (auto _ : state) {
                values.push(value);
                values.pop();
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
        }

        template<typename Container>
        void copy(benchmark::State& state) {
            const std::size_t count = size_of(state);
            using value_type = typename Container::value_type;
            const value_type value = make_value<value_type>(1);
            Container values;
            for (std::size_t i = 0; i < count; ++i) {
                values.push(value);
            }
            for (auto _ : state) {
                Container copied(values);
                benchmark::DoNotOptimize(copied);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }
    } // namespace

    // ── Registration ────────────────────────────────────────────────────────
    BENCHMARK(fill_and_drain<queue<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(fill_and_drain<std::queue<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(push_pop<queue<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(push_pop<std::queue<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(copy<queue<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(copy<std::queue<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(fill_and_drain<queue<std::string>>)->Arg(1024)->Arg(65536);
    BENCHMARK(fill_and_drain<std::queue<std::string>>)
        ->Arg(1024)
        ->Arg(65536);

    BENCHMARK(push_pop<queue<std::string>>)->Arg(1024)->Arg(65536);
    BENCHMARK(push_pop<std::queue<std::string>>)->Arg(1024)->Arg(65536);

    BENCHMARK(copy<queue<std::string>>)->Arg(1024)->Arg(65536);
    BENCHMARK(copy<std::queue<std::string>>)->Arg(1024)->Arg(65536);
} // namespace containers::queue_benchmarks
