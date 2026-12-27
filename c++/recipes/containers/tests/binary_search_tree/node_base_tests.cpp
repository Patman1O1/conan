// ISO C Includes

// ISO C++ Includes
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/binary_search_tree/node_base.hpp"

namespace containers::detail::binary_search_tree::node_base_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using binary_search_tree::node_base;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        // Links up this tree, whose nodes are named in order:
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
            struct node_base sentinel;

            struct node_base a;

            struct node_base b;

            struct node_base c;

            struct node_base d;

            struct node_base e;

            // ── Constructors ────────────────────────────────────────────────
            method_tests() : sentinel(nullptr, &d, &e),
                             a(&d, nullptr, &c),
                             b(&c, nullptr, nullptr),
                             c(&a, &b, nullptr),
                             d(&sentinel, &a, &e),
                             e(&d, nullptr, nullptr) {}
        };
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__has_no_links) {
        constexpr struct node_base node;

        static_assert(node.parent == nullptr);
        static_assert(node.left == nullptr);
        static_assert(node.right == nullptr);
        static_assert(std::is_nothrow_default_constructible_v<node_base>);

        SUCCEED();
    }

    TEST_F(constructor_tests, links_constructor__sets_links) {
        struct node_base parent;
        struct node_base left;
        struct node_base right;
        const struct node_base node(&parent, &left, &right);

        EXPECT_EQ(node.parent, &parent);
        EXPECT_EQ(node.left, &left);
        EXPECT_EQ(node.right, &right);
    }

    TEST_F(constructor_tests, copy_and_move_constructors) {
        struct node_base other;
        struct node_base src_node(&other, &other, &other);
        const struct node_base copy = src_node;

        EXPECT_EQ(copy, src_node);

        const struct node_base moved = std::move(src_node);

        EXPECT_EQ(moved, copy);
        EXPECT_EQ(src_node, node_base());
        static_assert(std::is_trivially_copy_constructible_v<node_base>);
        static_assert(std::is_nothrow_move_constructible_v<node_base>);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_and_move_assignment) {
        struct node_base other;
        struct node_base src_node(&other, nullptr, &other);
        struct node_base copy;
        struct node_base moved;

        copy = src_node;

        EXPECT_EQ(copy, src_node);

        moved = std::move(src_node);

        EXPECT_EQ(moved, copy);
        EXPECT_EQ(src_node, node_base());

        auto& self = moved;
        moved = std::move(self);

        EXPECT_EQ(moved, copy);
    }

    TEST_F(operator_tests, equality__compares_every_link) {
        struct node_base other;
        const struct node_base node;

        EXPECT_NE(node, node_base(&other, nullptr, nullptr));
        EXPECT_NE(node, node_base(nullptr, &other, nullptr));
        EXPECT_NE(node, node_base(nullptr, nullptr, &other));
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, has_links) {
        EXPECT_FALSE(this->sentinel.has_parent());
        EXPECT_TRUE(this->d.has_parent());
        EXPECT_TRUE(this->c.has_left());
        EXPECT_FALSE(this->c.has_right());
        EXPECT_FALSE(this->a.has_left());
        EXPECT_TRUE(this->a.has_right());
    }

    TEST_F(method_tests, min_and_max) {
        EXPECT_EQ(this->d.min(), &this->a);
        EXPECT_EQ(this->d.max(), &this->e);
        EXPECT_EQ(this->c.min(), &this->b);
        EXPECT_EQ(this->a.max(), &this->c);
        EXPECT_EQ(this->b.min(), &this->b);
        EXPECT_EQ(this->b.max(), &this->b);
    }

    TEST_F(method_tests, next__follows_order_to_sentinel) {
        EXPECT_EQ(this->a.next(), &this->b);
        EXPECT_EQ(this->b.next(), &this->c);
        EXPECT_EQ(this->c.next(), &this->d);
        EXPECT_EQ(this->d.next(), &this->e);
        EXPECT_EQ(this->e.next(), &this->sentinel);
    }

    TEST_F(method_tests, prev__follows_order_to_null) {
        EXPECT_EQ(this->sentinel.prev(), &this->e);
        EXPECT_EQ(this->e.prev(), &this->d);
        EXPECT_EQ(this->d.prev(), &this->c);
        EXPECT_EQ(this->c.prev(), &this->b);
        EXPECT_EQ(this->b.prev(), &this->a);
        EXPECT_EQ(this->a.prev(), nullptr);
        EXPECT_EQ(node_base().prev(), nullptr);
    }
} // namespace containers::detail::binary_search_tree::node_base_testing
