// ISO C Includes

// ISO C++ Includes
#include <memory>
#include <string>
#include <type_traits>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/circular_inplace_vector/slot.hpp"

namespace containers::detail::circular_inplace_vector::slot_testing {
    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class layout_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};
    } // namespace

    // ── Layout Tests ────────────────────────────────────────────────────────
    TEST_F(layout_tests, has_size_and_alignment_of_value) {
        static_assert(sizeof(slot<char>) == sizeof(char));
        static_assert(sizeof(slot<std::string>) == sizeof(std::string));
        static_assert(alignof(slot<std::string>) == alignof(std::string));

        SUCCEED();
    }

    TEST_F(layout_tests, is_trivial_when_value_is) {
        static_assert(std::is_trivially_copyable_v<slot<int>>);
        static_assert(!std::is_copy_constructible_v<slot<std::string>>);
        static_assert(!std::is_trivially_destructible_v<slot<std::string>>);

        SUCCEED();
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, construct_and_destroy) {
        const std::shared_ptr<int> value = std::make_shared<int>(1);
        slot<std::shared_ptr<int>> place;

        EXPECT_EQ(&place.construct(value), &place.value);
        EXPECT_EQ(value.use_count(), 2);

        place.destroy();

        EXPECT_EQ(value.use_count(), 1);
    }

    TEST_F(method_tests, can_be_reused_in_constant_expression) {
        static_assert([] {
            slot<int> place;
            place.construct(1);
            place.destroy();
            place.construct(2);
            return place.value == 2;
        }());

        SUCCEED();
    }
} // namespace containers::detail::circular_inplace_vector::slot_testing
