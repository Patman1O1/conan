// ISO C Includes
#include <cstddef>
#include <cstdint>

// ISO C++ Includes
#include <algorithm>
#include <forward_list>
#include <iterator>
#include <random>
#include <vector>

// Google Benchmark Includes
#include <benchmark/benchmark.h>

// Local Includes
#include <containers/circular_forward_list.hpp>

// Compares `circular_forward_list` with `std::forward_list`, the closest type
// in the standard library. Compare the lines that differ only in the
// container.
namespace containers::circular_forward_list_benchmarks {
    namespace {
        // ── Helpers ─────────────────────────────────────────────────────────
        // Element number `i`.
        template<typename T>
        [[nodiscard]]
        auto make_value(const std::size_t i) -> T {
            return static_cast<T>(i);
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

        // Adds every element of `pool` to the end of `values`.
        template<typename Container>
        void link_all(
            Container& values,
            std::vector<typename Container::value_type>& pool
        ) {
            if constexpr (requires { values.push_back(pool.front()); }) {
                for (auto& element : pool) {
                    values.push_back(element);
                }
            } else {
                auto last = values.before_begin();
                for (auto& element : pool) {
                    last = values.insert_after(last, element);
                }
            }
        }

        // ── Benchmarks ──────────────────────────────────────────────────────
        // Fills an empty list, and destroys it.
        template<typename Container>
        void push_back(benchmark::State& state) {
            auto pool = elements_for<Container>(state);
            for (auto _ : state) {
                Container values;
                link_all(values, pool);
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        // Fills an empty list from the front, and destroys it.
        template<typename Container>
        void push_front(benchmark::State& state) {
            auto pool = elements_for<Container>(state);
            for (auto _ : state) {
                Container values;
                for (auto& element : pool) {
                    values.push_front(element);
                }
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        // Empties a full list one element at a time.
        template<typename Container>
        void pop_front(benchmark::State& state) {
            auto pool = elements_for<Container>(state);
            Container values;
            for (auto _ : state) {
                state.PauseTiming();
                link_all(values, pool);
                state.ResumeTiming();
                while (!values.empty()) {
                    values.pop_front();
                }
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        // Visits elements in the order they were added.
        template<typename Container>
        void iterate(benchmark::State& state) {
            auto pool = elements_for<Container>(state);
            Container values;
            link_all(values, pool);
            for (auto _ : state) {
                benchmark::DoNotOptimize(values);
                std::int64_t sum = 0;
                for (const auto& element : values) {
                    sum += element;
                }
                benchmark::DoNotOptimize(sum);
            }
            count_items(state);
        }

        // Visits elements after sorting them, so that neighbours in the list
        // are far apart in memory.
        template<typename Container>
        void iterate_sorted(benchmark::State& state) {
            auto pool = elements_for<Container>(state);
            Container values;
            link_all(values, pool);
            values.sort();
            for (auto _ : state) {
                benchmark::DoNotOptimize(values);
                std::int64_t sum = 0;
                for (const auto& element : values) {
                    sum += element;
                }
                benchmark::DoNotOptimize(sum);
            }
            count_items(state);
        }

        // Inserts a new element after each of the elements, and destroys the
        // list.
        template<typename Container>
        void insert_between(benchmark::State& state) {
            const std::size_t count = size_of(state);
            const int value = 1;
            for (auto _ : state) {
                state.PauseTiming();
                Container values(count, value);
                state.ResumeTiming();
                if constexpr (requires { values.before_begin(); }) {
                    for (auto it = values.begin(); it != values.end(); ++it) {
                        it = values.insert_after(it, value);
                    }
                } else {
                    for (auto it = values.begin(); it != values.end(); ++it) {
                        it = values.insert(std::next(it), value);
                    }
                }
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        template<typename Container>
        void sort(benchmark::State& state) {
            auto pool = elements_for<Container>(state);
            Container values;
            for (auto _ : state) {
                state.PauseTiming();
                values.clear();
                link_all(values, pool);
                state.ResumeTiming();
                values.sort();
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        template<typename Container>
        void reverse(benchmark::State& state) {
            auto pool = elements_for<Container>(state);
            Container values;
            link_all(values, pool);
            for (auto _ : state) {
                values.reverse();
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        // Removes a random half of the elements. They are all even, so half of
        // them are multiples of 4.
        template<typename Container>
        void remove_half(benchmark::State& state) {
            auto pool = elements_for<Container>(state);
            Container values;
            for (auto _ : state) {
                state.PauseTiming();
                values.clear();
                link_all(values, pool);
                state.ResumeTiming();
                values.remove_if([](const auto& element) {
                    return element % 4 == 0;
                });
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        template<typename Container>
        void copy(benchmark::State& state) {
            auto pool = elements_for<Container>(state);
            Container values;
            link_all(values, pool);
            for (auto _ : state) {
                Container copied(values);
                benchmark::DoNotOptimize(copied);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        // Moves the first element to the end. The standard list does it by
        // splicing.
        template<typename Container>
        void rotate(benchmark::State& state) {
            auto pool = elements_for<Container>(state);
            Container values;
            link_all(values, pool);
            if constexpr (requires { values.rotate_left(); }) {
                for (auto _ : state) {
                    values.rotate_left();
                    benchmark::DoNotOptimize(values);
                    benchmark::ClobberMemory();
                }
            } else if constexpr (requires { values.before_begin(); }) {
                auto last = values.before_begin();
                while (std::next(last) != values.end()) {
                    ++last;
                }
                for (auto _ : state) {
                    values.splice_after(last, values, values.before_begin());
                    ++last;
                    benchmark::DoNotOptimize(values);
                    benchmark::ClobberMemory();
                }
            } else {
                for (auto _ : state) {
                    values.splice(values.end(), values, values.begin());
                    benchmark::DoNotOptimize(values);
                    benchmark::ClobberMemory();
                }
            }
        }
    } // namespace

    // ── Registration ────────────────────────────────────────────────────────
    BENCHMARK(push_back<circular_forward_list<int>>)
        ->Arg(1024)
        ->Arg(65536);
    BENCHMARK(push_back<std::forward_list<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(push_front<circular_forward_list<int>>)
        ->Arg(1024)
        ->Arg(65536);
    BENCHMARK(push_front<std::forward_list<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(pop_front<circular_forward_list<int>>)
        ->Arg(1024)
        ->Arg(65536);
    BENCHMARK(pop_front<std::forward_list<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(iterate<circular_forward_list<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(iterate<std::forward_list<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(iterate_sorted<circular_forward_list<int>>)
        ->Arg(1024)
        ->Arg(65536);
    BENCHMARK(iterate_sorted<std::forward_list<int>>)
        ->Arg(1024)
        ->Arg(65536);

    BENCHMARK(insert_between<circular_forward_list<int>>)
        ->Arg(1024)
        ->Arg(65536);
    BENCHMARK(insert_between<std::forward_list<int>>)
        ->Arg(1024)
        ->Arg(65536);

    BENCHMARK(sort<circular_forward_list<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(sort<std::forward_list<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(reverse<circular_forward_list<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(reverse<std::forward_list<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(remove_half<circular_forward_list<int>>)
        ->Arg(1024)
        ->Arg(65536);
    BENCHMARK(remove_half<std::forward_list<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(copy<circular_forward_list<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(copy<std::forward_list<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(rotate<circular_forward_list<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(rotate<std::forward_list<int>>)->Arg(1024)->Arg(65536);
} // namespace containers::circular_forward_list_benchmarks
