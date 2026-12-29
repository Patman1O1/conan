// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <memory>
#include <string>
#include <type_traits>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/inplace_vector/storage.hpp"

namespace containers::detail::inplace_vector::storage_testing {
    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class layout_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // ── `struct pinned` Definition ──────────────────────────────────────
        // Trivial to destroy, but can't be copied or moved.
        struct pinned {
            // ── Fields ──────────────────────────────────────────────────────
            int value = 0;

            // ── Constructors ────────────────────────────────────────────────
            constexpr pinned() noexcept = default;

            constexpr explicit pinned(const int value) noexcept
                : value(value) {}

            pinned(const struct pinned&) = delete;

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(const struct pinned&) -> struct pinned& = delete;
        };
    } // namespace

    // ── Layout Tests ────────────────────────────────────────────────────────
    TEST_F(layout_tests, is_trivial_when_value_is) {
        static_assert(std::is_trivially_copyable_v<storage<int, 3>>);
        static_assert(std::is_trivially_destructible_v<storage<int, 3>>);
        static_assert(!std::is_copy_constructible_v<storage<std::string, 3>>);

        SUCCEED();
    }

    TEST_F(layout_tests, zero_capacity_is_empty) {
        static_assert(std::is_empty_v<storage<int, 0>>);
        static_assert(std::is_empty_v<storage<std::string, 0>>);

        SUCCEED();
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, construct_and_destroy) {
        const std::shared_ptr<int> value = std::make_shared<int>(1);
        storage<std::shared_ptr<int>, 2> elements;

        for (std::size_t i = 0; i < 2; ++i) {
            EXPECT_EQ(&elements.construct(value), elements.data() + i);
            elements.set_size(i + 1);
        }
        EXPECT_EQ(value.use_count(), 3);

        elements.destroy(1);
        elements.destroy(0);
        elements.set_size(0);

        EXPECT_EQ(value.use_count(), 1);
    }

    TEST_F(method_tests, construct__immovable_in_constant_expression) {
        static_assert([] {
            storage<struct pinned, 2> elements;
            elements.construct(1);
            elements.set_size(1);
            elements.construct(2);
            elements.set_size(2);
            return elements.data()[0].value == 1 &&
                   elements.data()[1].value == 2;
        }());

        SUCCEED();
    }
} // namespace containers::detail::inplace_vector::storage_testing
