// ISO C Includes
#include <cstddef>
#include <cstdint>

// ISO C++ Includes
#include <algorithm>
#include <concepts>
#include <random>
#include <string>
#include <vector>
#include <version>
#ifdef __cpp_lib_inplace_vector
    #include <inplace_vector>
#endif

// Google Benchmark Includes
#include <benchmark/benchmark.h>

// Local Includes
#include <containers/circular_inplace_vector.hpp>

// Compares `circular_inplace_vector` with `std::inplace_vector`, the closest
// type in the standard library. Standard libraries without `<inplace_vector>`
// run only our half. Compare the lines that differ only in the container.
namespace containers::circular_inplace_vector_benchmarks {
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

        // Adds to the front in the best way the container has.
        template<typename Container, typename T>
        void add_front(Container& values, const T& value) {
            if constexpr (requires { values.push_front(value); }) {
                values.push_front(value);
            } else {
                values.insert(values.begin(), value);
            }
        }

        // Removes the first element in the best way the container has.
        template<typename Container>
        void remove_front(Container& values) {
            if constexpr (requires { values.pop_front(); }) {
                values.pop_front();
            } else {
                values.erase(values.begin());
            }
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

        template<typename Container>
        void unchecked_push_back(benchmark::State& state) {
            const std::size_t count = size_of(state);
            using value_type = typename Container::value_type;
            const value_type value = make_value<value_type>(1);
            for (auto _ : state) {
                Container values;
                for (std::size_t i = 0; i < count; ++i) {
                    values.unchecked_push_back(value);
                }
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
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

        // Fills an empty container from the front, and destroys it.
        template<typename Container>
        void push_front(benchmark::State& state) {
            const std::size_t count = size_of(state);
            using value_type = typename Container::value_type;
            const value_type value = make_value<value_type>(1);
            for (auto _ : state) {
                Container values;
                for (std::size_t i = 0; i < count; ++i) {
                    add_front(values, value);
                }
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        // Adds one element at the back and removes one from the front, as a
        // queue of a steady size does.
        template<typename Container>
        void fifo(benchmark::State& state) {
            using value_type = typename Container::value_type;
            Container values = filled<Container>(size_of(state) - 1);
            const value_type value = make_value<value_type>(1);
            for (auto _ : state) {
                values.push_back(value);
                remove_front(values);
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
        }
    } // namespace

    // ── Registration ────────────────────────────────────────────────────────
    BENCHMARK(push_back<circular_inplace_vector<int, 1024>>)
        ->Arg(64)
        ->Arg(1000);
    BENCHMARK(push_back<circular_inplace_vector<std::string, 1024>>)
        ->Arg(64)
        ->Arg(1000);

    BENCHMARK(unchecked_push_back<circular_inplace_vector<int, 1024>>)
        ->Arg(64)
        ->Arg(1000);

    BENCHMARK(iterate<circular_inplace_vector<int, 1024>>)
        ->Arg(64)
        ->Arg(1000);

    BENCHMARK(index<circular_inplace_vector<int, 1024>>)
        ->Arg(64)
        ->Arg(1000);

    BENCHMARK(copy<circular_inplace_vector<int, 1024>>)
        ->Arg(64)
        ->Arg(1000);
    BENCHMARK(copy<circular_inplace_vector<std::string, 1024>>)
        ->Arg(64)
        ->Arg(1000);

    BENCHMARK(insert_middle<circular_inplace_vector<int, 1024>>)
        ->Arg(64)
        ->Arg(1000);
    BENCHMARK(insert_middle<circular_inplace_vector<std::string, 1024>>)
        ->Arg(64)
        ->Arg(1000);

    BENCHMARK(erase_middle<circular_inplace_vector<int, 1024>>)
        ->Arg(64)
        ->Arg(1000);

    BENCHMARK(sort<circular_inplace_vector<int, 1024>>)
        ->Arg(64)
        ->Arg(1000);

    BENCHMARK(push_front<circular_inplace_vector<int, 1024>>)
        ->Arg(64)
        ->Arg(1000);

    BENCHMARK(fifo<circular_inplace_vector<int, 1024>>)
        ->Arg(64)
        ->Arg(1000);

#ifdef __cpp_lib_inplace_vector
    BENCHMARK(push_back<std::inplace_vector<int, 1024>>)
        ->Arg(64)
        ->Arg(1000);
    BENCHMARK(push_back<std::inplace_vector<std::string, 1024>>)
        ->Arg(64)
        ->Arg(1000);

    BENCHMARK(unchecked_push_back<std::inplace_vector<int, 1024>>)
        ->Arg(64)
        ->Arg(1000);

    BENCHMARK(iterate<std::inplace_vector<int, 1024>>)->Arg(64)->Arg(1000);

    BENCHMARK(index<std::inplace_vector<int, 1024>>)->Arg(64)->Arg(1000);

    BENCHMARK(copy<std::inplace_vector<int, 1024>>)->Arg(64)->Arg(1000);
    BENCHMARK(copy<std::inplace_vector<std::string, 1024>>)
        ->Arg(64)
        ->Arg(1000);

    BENCHMARK(insert_middle<std::inplace_vector<int, 1024>>)
        ->Arg(64)
        ->Arg(1000);
    BENCHMARK(insert_middle<std::inplace_vector<std::string, 1024>>)
        ->Arg(64)
        ->Arg(1000);

    BENCHMARK(erase_middle<std::inplace_vector<int, 1024>>)
        ->Arg(64)
        ->Arg(1000);

    BENCHMARK(sort<std::inplace_vector<int, 1024>>)->Arg(64)->Arg(1000);

    BENCHMARK(push_front<std::inplace_vector<int, 1024>>)
        ->Arg(64)
        ->Arg(1000);

    BENCHMARK(fifo<std::inplace_vector<int, 1024>>)->Arg(64)->Arg(1000);
#endif
} // namespace containers::circular_inplace_vector_benchmarks

// ── Main ────────────────────────────────────────────────────────────────────
BENCHMARK_MAIN();
