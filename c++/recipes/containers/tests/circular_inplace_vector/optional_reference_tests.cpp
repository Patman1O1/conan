// ISO C Includes

// ISO C++ Includes
#include <optional>
#include <string>
#include <type_traits>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/circular_inplace_vector/optional_reference.hpp"

namespace containers::detail::circular_inplace_vector::
    optional_reference_testing {
    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};
    } // namespace

    // These also hold for `std::optional<T&>`, so they check that the two are
    // interchangeable, whichever one the standard library gives.

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_and_nullopt_are_empty) {
        static_assert(!optional_reference<int>().has_value());
        static_assert(!optional_reference<int>(std::nullopt).has_value());

        SUCCEED();
    }

    TEST_F(constructor_tests, refers_to_value) {
        int value = 1;
        const optional_reference<int> ref(value);

        *ref = 2;

        EXPECT_EQ(value, 2);
        EXPECT_EQ(&*ref, &value);
    }

    TEST_F(constructor_tests, does_not_bind_to_temporary) {
        static_assert(!std::is_constructible_v<optional_reference<int>, int>);

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, bool_and_nullopt) {
        int value = 1;
        const optional_reference<int> ref(value);
        const optional_reference<int> none;

        EXPECT_TRUE(static_cast<bool>(ref));
        EXPECT_FALSE(static_cast<bool>(none));
        EXPECT_TRUE(ref != std::nullopt);
        EXPECT_TRUE(none == std::nullopt);
    }

    TEST_F(operator_tests, arrow) {
        std::string value = "abc";
        const optional_reference<std::string> ref(value);

        EXPECT_EQ(ref->size(), 3);
    }

    TEST_F(operator_tests, assignment_rebinds) {
        int first = 1;
        int second = 2;
        optional_reference<int> ref(first);

        ref = optional_reference<int>(second);

        EXPECT_EQ(&*ref, &second);
        EXPECT_EQ(first, 1);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, value_throws_when_empty) {
        int value = 1;

        EXPECT_EQ(&optional_reference<int>(value).value(), &value);
        EXPECT_THROW(
            (void)optional_reference<int>().value(),
            std::bad_optional_access
        );
    }

    TEST_F(method_tests, value_or) {
        int value = 1;

        EXPECT_EQ(optional_reference<int>(value).value_or(5), 1);
        EXPECT_EQ(optional_reference<int>().value_or(5), 5);
    }

    TEST_F(method_tests, reset) {
        int value = 1;
        optional_reference<int> ref(value);

        ref.reset();

        EXPECT_FALSE(ref.has_value());
    }
} // namespace containers::detail::circular_inplace_vector::
  // optional_reference_testing
