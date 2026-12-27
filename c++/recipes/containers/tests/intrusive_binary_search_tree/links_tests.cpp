// ISO C++ Includes
#include <type_traits>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/intrusive_binary_search_tree/links.hpp"

namespace containers::detail::intrusive_binary_search_tree::links_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using intrusive_binary_search_tree::links;

    namespace {
        // ── `struct test_hook` Definition ───────────────────────────────────
        // Stands in for a real hook, whose links are private.
        struct test_hook {
            // ── Fields ──────────────────────────────────────────────────────
            struct links<test_hook> links_;
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using test_links = links<test_hook>;

        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        // Links up this tree, whose hooks are named in order:
        //
        //         d
        //       /   \.
        //      a     e
        //       \.
        //        c
        //       /
        //      b
        class method_tests : public ::testing::Test {
        protected:
            // ── Fields ──────────────────────────────────────────────────────
            struct test_hook sentinel;

            struct test_hook a;

            struct test_hook b;

            struct test_hook c;

            struct test_hook d;

            struct test_hook e;

            // ── Constructors ────────────────────────────────────────────────
            method_tests() : sentinel{{nullptr, &d, &e}},
                             a{{&d, nullptr, &c}},
                             b{{&c, nullptr, nullptr}},
                             c{{&a, &b, nullptr}},
                             d{{&sentinel, &a, &e}},
                             e{{&d, nullptr, nullptr}} {}
        };
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__has_no_links) {
        constexpr test_links none;

        static_assert(!none.has_parent());
        static_assert(!none.has_left());
        static_assert(!none.has_right());
        static_assert(std::is_nothrow_default_constructible_v<test_links>);

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, equality) {
        struct test_hook hook;

        EXPECT_EQ(test_links(), test_links());
        EXPECT_NE(test_links(&hook), test_links());
        EXPECT_NE(test_links(nullptr, &hook), test_links());
        EXPECT_NE(test_links(nullptr, nullptr, &hook), test_links());
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, has_links) {
        EXPECT_FALSE(this->sentinel.links_.has_parent());
        EXPECT_TRUE(this->d.links_.has_parent());
        EXPECT_FALSE(this->a.links_.has_left());
        EXPECT_TRUE(this->a.links_.has_right());
        EXPECT_TRUE(this->c.links_.has_left());
        EXPECT_FALSE(this->c.links_.has_right());
    }

    TEST_F(method_tests, min_and_max) {
        EXPECT_EQ(test_links::min(&this->d), &this->a);
        EXPECT_EQ(test_links::max(&this->d), &this->e);
        EXPECT_EQ(test_links::min(&this->c), &this->b);
        EXPECT_EQ(test_links::max(&this->a), &this->c);
        EXPECT_EQ(test_links::min(&this->b), &this->b);
        EXPECT_EQ(test_links::max(&this->b), &this->b);
    }

    TEST_F(method_tests, next) {
        EXPECT_EQ(test_links::next(&this->a), &this->b);
        EXPECT_EQ(test_links::next(&this->b), &this->c);
        EXPECT_EQ(test_links::next(&this->c), &this->d);
        EXPECT_EQ(test_links::next(&this->d), &this->e);
        EXPECT_EQ(test_links::next(&this->e), &this->sentinel);
    }

    TEST_F(method_tests, prev) {
        EXPECT_EQ(test_links::prev(&this->sentinel), &this->e);
        EXPECT_EQ(test_links::prev(&this->e), &this->d);
        EXPECT_EQ(test_links::prev(&this->d), &this->c);
        EXPECT_EQ(test_links::prev(&this->c), &this->b);
        EXPECT_EQ(test_links::prev(&this->b), &this->a);
        EXPECT_EQ(test_links::prev(&this->a), nullptr);
    }
} // namespace containers::detail::intrusive_binary_search_tree::links_testing
