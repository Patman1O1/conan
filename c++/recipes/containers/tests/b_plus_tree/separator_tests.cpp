// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <memory>
#include <string>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/b_plus_tree/leaf_node.hpp"
#include "containers/detail/b_plus_tree/separator.hpp"

namespace containers::detail::b_plus_tree::separator_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using b_plus_tree::copies_key;
    using b_plus_tree::leaf_node;
    using b_plus_tree::separator;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constant_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};
    } // namespace

    // ── Constant Tests ──────────────────────────────────────────────────────
    TEST_F(constant_tests, copies_key) {
        struct large {
            std::byte bytes[100];
        };

        struct move_only {
            move_only(struct move_only&&) = default;
        };

        static_assert(copies_key<int>);
        static_assert(copies_key<const char*>);
        static_assert(!copies_key<std::string>);
        static_assert(!copies_key<std::unique_ptr<int>>);
        static_assert(!copies_key<struct large>);
        static_assert(!copies_key<struct move_only>);

        SUCCEED();
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, key__copied) {
        struct leaf_node<int> leaf;
        std::construct_at(&leaf.slots[0].value, 5);

        const separator<int> made(&leaf);
        leaf.value(0) = 6;

        EXPECT_EQ(made.key(), 5);
    }

    TEST_F(method_tests, key__referred_to) {
        struct leaf_node<std::string> leaf;
        std::construct_at(&leaf.slots[0].value, "a");

        const separator<std::string> made(&leaf);
        leaf.value(0) = "b";

        EXPECT_EQ(made.key(), "b");
        EXPECT_EQ(&made.key(), &leaf.value(0));

        std::destroy_at(&leaf.slots[0].value);
    }
} // namespace containers::detail::b_plus_tree::separator_testing
