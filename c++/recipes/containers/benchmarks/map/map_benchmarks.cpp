// ISO C Includes
#include <cstddef>
#include <cstdint>

// ISO C++ Includes
#include <algorithm>
#include <concepts>
#include <map>
#include <random>
#include <string>
#include <vector>

// Google Benchmark Includes
#include <benchmark/benchmark.h>

// Local Includes
#include <containers/map.hpp>

// Compares `map` with `std::map`, the closest type in the standard library.
// Compare the lines that differ only in the container.
namespace containers::map_benchmarks {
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
        void refill(
            Container& values,
            const std::vector<typename Container::key_type>& pool
        ) {
            values.clear();
            for (const auto& key : pool) {
                values.try_emplace(key, 1);
            }
        }

        // ── Benchmarks ──────────────────────────────────────────────────────
        // Adds shuffled keys to an empty map, and destroys it.
        template<typename Container>
        void insert_random(benchmark::State& state) {
            using key_type = typename Container::key_type;
            const auto pool = shuffled<key_type>(size_of(state));
            for (auto _ : state) {
                Container values;
                for (const auto& key : pool) {
                    values.try_emplace(key, 1);
                }
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        // Like `insert_random`, but in ascending order.
        template<typename Container>
        void insert_sorted(benchmark::State& state) {
            using key_type = typename Container::key_type;
            auto pool = shuffled<key_type>(size_of(state));
            std::ranges::sort(pool);
            for (auto _ : state) {
                Container values;
                for (const auto& key : pool) {
                    values.try_emplace(key, 1);
                }
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        // Looks up every key, in another order than they were added.
        template<typename Container>
        void find_hit(benchmark::State& state) {
            using key_type = typename Container::key_type;
            const auto pool = shuffled<key_type>(size_of(state));
            Container values;
            refill(values, pool);
            auto keys = shuffled<key_type>(size_of(state));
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
            using key_type = typename Container::key_type;
            const auto pool = shuffled<key_type>(size_of(state));
            Container values;
            refill(values, pool);
            const auto keys = shuffled<key_type>(size_of(state), 1);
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

        // Looks for the first key after each of the missing ones.
        template<typename Container>
        void lower_bound(benchmark::State& state) {
            using key_type = typename Container::key_type;
            const auto pool = shuffled<key_type>(size_of(state));
            Container values;
            refill(values, pool);
            const auto keys = shuffled<key_type>(size_of(state), 1);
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

        // Changes every mapped value through `operator[]`.
        template<typename Container>
        void subscript(benchmark::State& state) {
            using key_type = typename Container::key_type;
            const auto pool = shuffled<key_type>(size_of(state));
            Container values;
            refill(values, pool);
            auto keys = pool;
            std::ranges::shuffle(keys, std::mt19937_64(7));
            for (auto _ : state) {
                for (const auto& key : keys) {
                    ++values[key];
                }
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        // Assigns to keys that are all there already.
        template<typename Container>
        void insert_or_assign(benchmark::State& state) {
            using key_type = typename Container::key_type;
            const auto pool = shuffled<key_type>(size_of(state));
            Container values;
            refill(values, pool);
            auto keys = pool;
            std::ranges::shuffle(keys, std::mt19937_64(7));
            for (auto _ : state) {
                for (const auto& key : keys) {
                    values.insert_or_assign(key, 2);
                }
                benchmark::DoNotOptimize(values);
                benchmark::ClobberMemory();
            }
            count_items(state);
        }

        template<typename Container>
        void iterate(benchmark::State& state) {
            using key_type = typename Container::key_type;
            const auto pool = shuffled<key_type>(size_of(state));
            Container values;
            refill(values, pool);
            for (auto _ : state) {
                benchmark::DoNotOptimize(values);
                std::int64_t sum = 0;
                for (const auto& [key, mapped] : values) {
                    sum += key + mapped;
                }
                benchmark::DoNotOptimize(sum);
            }
            count_items(state);
        }

        // Erases every key, in another order than they were added.
        template<typename Container>
        void erase_key(benchmark::State& state) {
            using key_type = typename Container::key_type;
            const auto pool = shuffled<key_type>(size_of(state));
            auto keys = pool;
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
            using key_type = typename Container::key_type;
            const auto pool = shuffled<key_type>(size_of(state));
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
    BENCHMARK(insert_random<map<int, int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(insert_random<std::map<int, int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(insert_sorted<map<int, int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(insert_sorted<std::map<int, int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(find_hit<map<int, int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(find_hit<std::map<int, int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(find_miss<map<int, int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(find_miss<std::map<int, int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(lower_bound<map<int, int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(lower_bound<std::map<int, int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(subscript<map<int, int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(subscript<std::map<int, int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(insert_or_assign<map<int, int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(insert_or_assign<std::map<int, int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(iterate<map<int, int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(iterate<std::map<int, int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(erase_key<map<int, int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(erase_key<std::map<int, int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(copy<map<int, int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(copy<std::map<int, int>>)->Arg(1024)->Arg(65536);

    BENCHMARK(insert_random<map<std::string, int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(insert_random<std::map<std::string, int>>)
        ->Arg(1024)
        ->Arg(65536);

    BENCHMARK(find_hit<map<std::string, int>>)->Arg(1024)->Arg(65536);
    BENCHMARK(find_hit<std::map<std::string, int>>)->Arg(1024)->Arg(65536);
} // namespace containers::map_benchmarks
