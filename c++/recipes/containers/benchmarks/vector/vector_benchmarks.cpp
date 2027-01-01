// ISO C Includes
#include <cstddef>
#include <cstdint>

// ISO C++ Includes
#include <array>
#include <algorithm>
#include <concepts>
#include <memory>
#include <random>
#include <string>
#include <utility>
#include <vector>

// Google Benchmark Includes
#include <benchmark/benchmark.h>

// Local Includes
#include <containers/vector.hpp>

// Compares `vector` with `std::vector`, the closest type in the standard
// library. Compare the lines that differ only in the container.
namespace containers::vector_benchmarks {
    namespace {
        // ── Helpers ─────────────────────────────────────────────────────────
        // Element number `i`. Strings are too long to be stored inline, so each
        // one allocates.
        template<typename T>
        [[nodiscard]]
        auto make_value(const std::size_t i) -> T {
            if constexpr (std::same_as<T, std::string>) {
                return "a string too long to be inline " + std::to_string(i);
            } else if constexpr (std::same_as<T, std::unique_ptr<int>>) {
                return std::make_unique<int>(static_cast<int>(i));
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

        // Reports the time per element, for benchmarks that handle every
        // element in each iteration.
        void count_items(benchmark::State& state) {
            state.SetItemsProcessed(state.iterations() * state.range(0));
        }

        template<typename Container>
        [[nodiscard]]
        auto filled(const std::size_t count) -> Container {
            Container values;
            for (std::size_t i = 0; i < count; ++i) {
                values.push_back(make_value<typename Container::value_type>(i));
            }
            return values;
        }

        // ── Benchmarks ──────────────────────────────────────────────────────
        // Fills an empty container, and destroys it.
        template<typename Container>
        void push_back(benchmark::State& state) {
            const std::size_t count = size_of(state);
            using value_type = typename Container::value_type;
            const value_type value = make_value<value_type>(1);
            for (auto _ : state) {
                Container values;
                for (std::size_t i = 0; i < count; ++i) {
                    values.push_back(value);
                }
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        // Like `push_back`, but without growing on the way.
        template<typename Container>
        void push_back_reserved(benchmark::State& state) {
            const std::size_t count = size_of(state);
            using value_type = typename Container::value_type;
            const value_type value = make_value<value_type>(1);
            for (auto _ : state) {
                Container values;
                values.reserve(count);
                for (std::size_t i = 0; i < count; ++i) {
                    values.push_back(value);
                }
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        // Moves every element to a bigger buffer, and then to one that fits
        // them exactly.
        template<typename Container>
        void reallocate(benchmark::State& state) {
            const std::size_t count = size_of(state);
            Container values = filled<Container>(count);
            values.shrink_to_fit();
            for (auto _ : state) {
                values.reserve(2 * count);
                benchmark::DoNotOptimize(values);
                values.shrink_to_fit();
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            state.SetItemsProcessed(state.iterations() * state.range(0) * 2);
        }

        template<typename Container>
        void iterate(benchmark::State& state) {
            Container values = filled<Container>(size_of(state));
            for (auto _ : state) {
                benchmark::DoNotOptimize(values);
                std::int64_t sum = 0;
                for (const auto& value : values) {
                    sum += value;
                }
                benchmark::DoNotOptimize(sum);
            }
            count_items(state);
        }

        // Reads every element through `operator[]`.
        template<typename Container>
        void index(benchmark::State& state) {
            const std::size_t count = size_of(state);
            Container values = filled<Container>(count);
            for (auto _ : state) {
                benchmark::DoNotOptimize(values);
                std::int64_t sum = 0;
                for (std::size_t i = 0; i < count; ++i) {
                    sum += values[i];
                }
                benchmark::DoNotOptimize(sum);
            }
            count_items(state);
        }

        template<typename Container>
        void copy(benchmark::State& state) {
            const Container values = filled<Container>(size_of(state));
            for (auto _ : state) {
                Container copied(values);
                benchmark::DoNotOptimize(copied);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        // Inserts one element in the middle, and removes the last one to keep
        // the size.
        template<typename Container>
        void insert_middle(benchmark::State& state) {
            const std::size_t count = size_of(state);
            using value_type = typename Container::value_type;
            Container values = filled<Container>(count - 1);
            const value_type value = make_value<value_type>(1);
            const auto middle = static_cast<std::ptrdiff_t>(count / 2);
            for (auto _ : state) {
                values.insert(values.begin() + middle, value);
                values.pop_back();
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
        }

        // Erases one element from the middle, and adds one at the end to keep
        // the size.
        template<typename Container>
        void erase_middle(benchmark::State& state) {
            const std::size_t count = size_of(state);
            using value_type = typename Container::value_type;
            Container values = filled<Container>(count);
            const value_type value = make_value<value_type>(1);
            const auto middle = static_cast<std::ptrdiff_t>(count / 2);
            for (auto _ : state) {
                values.erase(values.begin() + middle);
                values.push_back(value);
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
        }

        // Like `insert_middle`, for elements that can't be copied: moves the
        // last element to the middle.
        template<typename Container>
        void insert_middle_moved(benchmark::State& state) {
            const std::size_t count = size_of(state);
            Container values = filled<Container>(count);
            const auto middle = static_cast<std::ptrdiff_t>(count / 2);
            for (auto _ : state) {
                auto value = std::move(values.back());
                values.pop_back();
                values.insert(values.begin() + middle, std::move(value));
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
        }

        // Like `erase_middle`, for elements that can't be copied: moves the
        // middle element to the end.
        template<typename Container>
        void erase_middle_moved(benchmark::State& state) {
            const std::size_t count = size_of(state);
            Container values = filled<Container>(count);
            const auto middle = static_cast<std::ptrdiff_t>(count / 2);
            for (auto _ : state) {
                auto value = std::move(values[count / 2]);
                values.erase(values.begin() + middle);
                values.push_back(std::move(value));
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
        }

        // Copies in the shuffled elements, and sorts them.
        template<typename Container>
        void sort(benchmark::State& state) {
            const auto pool = shuffled<int>(size_of(state));
            Container values(pool.begin(), pool.end());
            for (auto _ : state) {
                std::ranges::copy(pool, values.begin());
                std::ranges::sort(values);
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }
    } // namespace

    // ── Registration ────────────────────────────────────────────────────────
    BENCHMARK(push_back<vector<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(push_back<std::vector<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(push_back<vector<std::string>>)->Arg(1024)->Arg(65536);
    BENCHMARK(push_back<std::vector<std::string>>)->Arg(1024)->Arg(65536);

    BENCHMARK(push_back_reserved<vector<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(push_back_reserved<std::vector<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(reallocate<vector<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(reallocate<std::vector<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(reallocate<vector<std::unique_ptr<int>>>)->Arg(1024)->Arg(65536);
    BENCHMARK(reallocate<std::vector<std::unique_ptr<int>>>)
        ->Arg(1024)->Arg(65536);
    BENCHMARK(reallocate<vector<std::string>>)->Arg(1024)->Arg(65536);
    BENCHMARK(reallocate<std::vector<std::string>>)->Arg(1024)->Arg(65536);

    BENCHMARK(iterate<vector<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(iterate<std::vector<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(index<vector<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(index<std::vector<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(copy<vector<int>>)->Arg(16)->Arg(1024)->Arg(65536);
    BENCHMARK(copy<std::vector<int>>)->Arg(16)->Arg(1024)->Arg(65536);
    BENCHMARK(copy<vector<std::string>>)->Arg(1024)->Arg(65536);
    BENCHMARK(copy<std::vector<std::string>>)->Arg(1024)->Arg(65536);

    BENCHMARK(insert_middle<vector<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(insert_middle<std::vector<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(insert_middle<vector<std::string>>)->Arg(1024);
    BENCHMARK(insert_middle<std::vector<std::string>>)->Arg(1024);

    BENCHMARK(erase_middle<vector<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(erase_middle<std::vector<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(insert_middle_moved<vector<std::unique_ptr<int>>>)
        ->Arg(1024)->Arg(65536);
    BENCHMARK(insert_middle_moved<std::vector<std::unique_ptr<int>>>)
        ->Arg(1024)->Arg(65536);

    BENCHMARK(erase_middle_moved<vector<std::unique_ptr<int>>>)
        ->Arg(1024)->Arg(65536);
    BENCHMARK(erase_middle_moved<std::vector<std::unique_ptr<int>>>)
        ->Arg(1024)->Arg(65536);

    BENCHMARK(sort<vector<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(sort<std::vector<int>>)->Arg(1024)->Arg(65536);
} // namespace containers::vector_benchmarks

// ── Main ────────────────────────────────────────────────────────────────────
BENCHMARK_MAIN();
