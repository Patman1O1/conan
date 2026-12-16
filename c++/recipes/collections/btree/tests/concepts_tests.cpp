// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <functional>
#include <memory>
#include <memory_resource>
#include <string>

// Google Test Includes
#include <gtest/gtest.h>
#include <gmock/gmock.h>

// Local Includes
#include "collections/detail/btree/concepts.hpp"

namespace collections::detail::btree::concepts_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using collections::detail::btree::allocator_like;
    using collections::detail::btree::transparent;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class transparent_tests : public ::testing::Test {};

        class allocator_like_tests : public ::testing::Test {};

        // ── `struct transparent_compare` Definition ─────────────────────────
        struct transparent_compare {
            // ── Type Aliases ────────────────────────────────────────────────
            using is_transparent = void;

            // ── Operators ───────────────────────────────────────────────────
            template<typename T, typename U>
            [[nodiscard]]
            constexpr auto operator()(
                const T& lhs,
                const U& rhs
            ) const noexcept -> bool {
                return lhs < rhs;
            }
        };

        // ── `struct opaque_compare` Definition ──────────────────────────────
        // Compares values of any type, but doesn't say so with
        // `is_transparent`.
        struct opaque_compare {
            // ── Operators ───────────────────────────────────────────────────
            template<typename T, typename U>
            [[nodiscard]]
            constexpr auto operator()(
                const T& lhs,
                const U& rhs
            ) const noexcept -> bool {
                return lhs < rhs;
            }
        };

        // ── `struct minimal_allocator` Definition ───────────────────────────
        // Has only what `allocator_like` asks for.
        template<typename T>
        struct minimal_allocator {
            // ── Type Aliases ────────────────────────────────────────────────
            using value_type = T;

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto allocate(const std::size_t n) -> T* {
                return std::allocator<T>().allocate(n);
            }

            void deallocate(T* const ptr, const std::size_t n) noexcept {
                std::allocator<T>().deallocate(ptr, n);
            }
        };

        // ── `struct no_value_type_allocator` Definition ─────────────────────
        struct no_value_type_allocator {
            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto allocate(const std::size_t n) -> int* {
                return std::allocator<int>().allocate(n);
            }

            void deallocate(int* const ptr, const std::size_t n) noexcept {
                std::allocator<int>().deallocate(ptr, n);
            }
        };

        // ── `struct no_deallocate_allocator` Definition ─────────────────────
        struct no_deallocate_allocator {
            // ── Type Aliases ────────────────────────────────────────────────
            using value_type = int;

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto allocate(const std::size_t n) -> int* {
                return std::allocator<int>().allocate(n);
            }
        };
    } // namespace

    // ── `transparent` Tests ─────────────────────────────────────────────────
    TEST_F(transparent_tests, true_cases) {
        static_assert(transparent<std::less<>>);
        static_assert(transparent<std::greater<>>);
        static_assert(transparent<struct transparent_compare>);

        SUCCEED();
    }

    TEST_F(transparent_tests, false_cases) {
        static_assert(!transparent<std::less<int>>);
        static_assert(!transparent<std::greater<std::string>>);
        static_assert(!transparent<struct opaque_compare>);
        static_assert(!transparent<int>);

        SUCCEED();
    }

    // ── `allocator_like` Tests ──────────────────────────────────────────────
    TEST_F(allocator_like_tests, true_cases) {
        static_assert(allocator_like<std::allocator<int>>);
        static_assert(allocator_like<std::pmr::polymorphic_allocator<int>>);
        static_assert(allocator_like<struct minimal_allocator<int>>);

        SUCCEED();
    }

    TEST_F(allocator_like_tests, comparator_cases) {
        static_assert(!allocator_like<std::less<int>>);
        static_assert(!allocator_like<std::less<>>);
        static_assert(!allocator_like<struct transparent_compare>);

        SUCCEED();
    }

    TEST_F(allocator_like_tests, incomplete_allocator_cases) {
        static_assert(!allocator_like<struct no_value_type_allocator>);
        static_assert(!allocator_like<struct no_deallocate_allocator>);
        static_assert(!allocator_like<int>);

        SUCCEED();
    }
} // namespace collections::detail::btree::concepts_testing
