// ISO C Includes
#include <cstddef>
#include <cstdint>

// ISO C++ Includes
#include <algorithm>
#include <concepts>
#include <random>
#include <set>
#include <string>
#include <vector>

// Google Benchmark Includes
#include <benchmark/benchmark.h>

// Local Includes
#include <containers/binary_search_tree.hpp>

// Compares `binary_search_tree` with `std::set`, the closest type in the
// standard library. Ascending insertion only runs at the small size, because
// the tree does not balance itself and takes quadratic time. Compare the lines
// that differ only in the container.
namespace containers::binary_search_tree_benchmarks {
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

        template<typename Container>
        void refill(
            Container& values,
            std::vector<typename Container::value_type>& pool
        ) {
            values.clear();
            values.insert(pool.begin(), pool.end());
        }

        // ── Benchmarks ──────────────────────────────────────────────────────
        // Adds shuffled elements to an empty container, and destroys it.
        template<typename Container>
        void insert_random(benchmark::State& state) {
            auto pool = elements_for<Container>(state);
            for (auto _ : state) {
                Container values;
                for (auto& element : pool) {
                    values.insert(element);
                }
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        // Like `insert_random`, but in ascending order.
        template<typename Container>
        void insert_sorted(benchmark::State& state) {
            auto pool = elements_for<Container>(state);
            std::ranges::sort(pool);
            for (auto _ : state) {
                Container values;
                for (auto& element : pool) {
                    values.insert(element);
                }
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        // Looks up every element, in another order than they were added.
        template<typename Container>
        void find_hit(benchmark::State& state) {
            auto pool = elements_for<Container>(state);
            Container values;
            refill(values, pool);
            auto keys = elements_for<Container>(state);
            std::ranges::shuffle(keys, std::mt19937_64(7));
            for (auto _ : state) {
                std::size_t found = 0;
                for (const auto& key : keys) {
                    if (values.find(key) != values.end()) {
                        ++found;
                    }
                }
                benchmark::DoNotOptimize(found);
            }
            count_items(state);
        }

        // Looks up keys that are not there.
        template<typename Container>
        void find_miss(benchmark::State& state) {
            auto pool = elements_for<Container>(state);
            Container values;
            refill(values, pool);
            const auto keys = elements_for<Container>(state, 1);
            for (auto _ : state) {
                std::size_t found = 0;
                for (const auto& key : keys) {
                    if (values.find(key) != values.end()) {
                        ++found;
                    }
                }
                benchmark::DoNotOptimize(found);
            }
            count_items(state);
        }

        // Looks for the first element after each of the missing keys.
        template<typename Container>
        void lower_bound(benchmark::State& state) {
            auto pool = elements_for<Container>(state);
            Container values;
            refill(values, pool);
            const auto keys = elements_for<Container>(state, 1);
            for (auto _ : state) {
                std::size_t found = 0;
                for (const auto& key : keys) {
                    if (values.lower_bound(key) != values.end()) {
                        ++found;
                    }
                }
                benchmark::DoNotOptimize(found);
            }
            count_items(state);
        }

        template<typename Container>
        void iterate(benchmark::State& state) {
            auto pool = elements_for<Container>(state);
            Container values;
            refill(values, pool);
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

        // Erases every element by its key, in another order than they were
        // added.
        template<typename Container>
        void erase_key(benchmark::State& state) {
            auto pool = elements_for<Container>(state);
            auto keys = elements_for<Container>(state);
            std::ranges::shuffle(keys, std::mt19937_64(7));
            Container values;
            for (auto _ : state) {
                state.PauseTiming();
                refill(values, pool);
                state.ResumeTiming();
                for (const auto& key : keys) {
                    values.erase(key);
                }
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        template<typename Container>
        void copy(benchmark::State& state) {
            auto pool = elements_for<Container>(state);
            Container values;
            refill(values, pool);
            for (auto _ : state) {
                Container copied(values);
                benchmark::DoNotOptimize(copied);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }
    } // namespace

    // ── Registration ────────────────────────────────────────────────────────
    BENCHMARK(insert_random<binary_search_tree<int>>)
        ->Arg(1024)
        ->Arg(65536);
    BENCHMARK(insert_random<std::set<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(insert_sorted<binary_search_tree<int>>)->Arg(1024);
    BENCHMARK(insert_sorted<std::set<int>>)->Arg(1024);

    BENCHMARK(find_hit<binary_search_tree<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(find_hit<std::set<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(find_miss<binary_search_tree<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(find_miss<std::set<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(lower_bound<binary_search_tree<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(lower_bound<std::set<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(iterate<binary_search_tree<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(iterate<std::set<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(erase_key<binary_search_tree<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(erase_key<std::set<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(copy<binary_search_tree<int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(copy<std::set<int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(insert_random<binary_search_tree<std::string>>)
        ->Arg(1024)
        ->Arg(65536);
    BENCHMARK(insert_random<std::set<std::string>>)->Arg(1024)->Arg(65536);

    BENCHMARK(find_hit<binary_search_tree<std::string>>)
        ->Arg(1024)
        ->Arg(65536);
    BENCHMARK(find_hit<std::set<std::string>>)->Arg(1024)->Arg(65536);
} // namespace containers::binary_search_tree_benchmarks
