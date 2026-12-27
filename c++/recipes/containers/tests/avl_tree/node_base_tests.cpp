// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <array>
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/avl_tree/node_base.hpp"

namespace containers::detail::avl_tree::node_base_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using avl_tree::node_base;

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
        //
        // `d` is out of balance, because `a` is two taller than `e`.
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
                             a(&d, nullptr, &c, 3),
                             b(&c, nullptr, nullptr),
                             c(&a, &b, nullptr, 2),
                             d(&sentinel, &a, &e, 4),
                             e(&d, nullptr, nullptr) {}

            // ── Methods ─────────────────────────────────────────────────────
            // Expects the nodes to still be in order, whatever their shape.
            void expect_in_order() {
                EXPECT_EQ(this->sentinel.left->min(), &this->a);
                EXPECT_EQ(this->a.next(), &this->b);
                EXPECT_EQ(this->b.next(), &this->c);
                EXPECT_EQ(this->c.next(), &this->d);
                EXPECT_EQ(this->d.next(), &this->e);
                EXPECT_EQ(this->e.next(), &this->sentinel);
                EXPECT_EQ(this->sentinel.prev(), &this->e);
            }
        };

        // Links up a chain of three nodes. `top` and `middle` are its first
        // two, each given as its place in the order. Every such chain must
        // rebalance to the same shape, with the second in order on top.
        void expect_chain_rebalances(const int top, const int middle) {
            struct node_base sentinel;
            std::array<struct node_base, 3> nodes;
            const int bottom = 3 - top - middle;

            const auto link = [&](const int parent, const int child) {
                auto& parent_node = nodes.at(static_cast<std::size_t>(parent));
                auto& child_node = nodes.at(static_cast<std::size_t>(child));
                child_node.parent = &parent_node;
                if (child < parent) {
                    parent_node.left = &child_node;
                } else {
                    parent_node.right = &child_node;
                }
                parent_node.update_height();
            };

            link(middle, bottom);
            link(top, middle);
            struct node_base& root = nodes.at(static_cast<std::size_t>(top));
            root.parent = &sentinel;
            sentinel.left = &root;
            sentinel.right = &nodes[2];

            EXPECT_EQ(root.height, 3);
            EXPECT_EQ(root.rebalance(), &nodes[1]);
            EXPECT_EQ(sentinel, node_base(nullptr, &nodes[1], &nodes[2]));
            EXPECT_EQ(nodes[0], node_base(&nodes[1], nullptr, nullptr));
            EXPECT_EQ(
                nodes[1],
                node_base(&sentinel, &nodes[0], &nodes[2], 2)
            );
            EXPECT_EQ(nodes[2], node_base(&nodes[1], nullptr, nullptr));
        }
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__has_no_links) {
        constexpr struct node_base node;

        static_assert(node.parent == nullptr);
        static_assert(node.left == nullptr);
        static_assert(node.right == nullptr);
        static_assert(node.height == 1);
        static_assert(std::is_nothrow_default_constructible_v<node_base>);

        SUCCEED();
    }

    TEST_F(constructor_tests, links_constructor__sets_links) {
        struct node_base parent;
        struct node_base left;
        struct node_base right;
        const struct node_base node(&parent, &left, &right, 2);

        EXPECT_EQ(node.parent, &parent);
        EXPECT_EQ(node.left, &left);
        EXPECT_EQ(node.right, &right);
        EXPECT_EQ(node.height, 2);
        EXPECT_EQ(node_base(&parent, nullptr, nullptr).height, 1);
    }

    TEST_F(constructor_tests, copy_and_move_constructors) {
        struct node_base other;
        struct node_base src_node(&other, &other, &other, 2);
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
        struct node_base src_node(&other, nullptr, &other, 2);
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

    TEST_F(operator_tests, equality__compares_every_field) {
        struct node_base other;
        const struct node_base node;

        EXPECT_NE(node, node_base(&other, nullptr, nullptr));
        EXPECT_NE(node, node_base(nullptr, &other, nullptr));
        EXPECT_NE(node, node_base(nullptr, nullptr, &other));
        EXPECT_NE(node, node_base(nullptr, nullptr, nullptr, 2));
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

    TEST_F(method_tests, height_and_balance) {
        EXPECT_EQ(node_base::height_of(nullptr), 0);
        EXPECT_EQ(node_base::height_of(&this->c), 2);
        EXPECT_EQ(this->b.balance(), 0);
        EXPECT_EQ(this->a.balance(), -2);
        EXPECT_EQ(this->d.balance(), 2);

        this->a.height = 9;
        this->a.update_height();

        EXPECT_EQ(this->a.height, 3);
    }

    TEST_F(method_tests, replace_with) {
        // The root is the sentinel's left, even when it is the last node too.
        this->sentinel.right = &this->d;
        this->d.replace_with(&this->a);

        EXPECT_EQ(this->sentinel.left, &this->a);
        EXPECT_EQ(this->sentinel.right, &this->d);
        EXPECT_EQ(this->a.parent, &this->sentinel);

        this->c.replace_with(nullptr);

        EXPECT_EQ(this->a.right, nullptr);
    }

    TEST_F(method_tests, rotate_left) {
        EXPECT_EQ(this->a.rotate_left(), &this->c);
        EXPECT_EQ(this->a, node_base(&this->c, nullptr, &this->b, 2));
        EXPECT_EQ(this->b.parent, &this->a);
        EXPECT_EQ(this->c.parent, &this->d);
        EXPECT_EQ(this->d.left, &this->c);
        this->expect_in_order();
    }

    TEST_F(method_tests, rotate_right) {
        EXPECT_EQ(this->d.rotate_right(), &this->a);
        EXPECT_EQ(this->sentinel.left, &this->a);
        EXPECT_EQ(this->a.parent, &this->sentinel);
        EXPECT_EQ(this->d, node_base(&this->a, &this->c, &this->e, 3));
        EXPECT_EQ(this->c.parent, &this->d);
        EXPECT_EQ(this->a.height, 4);
        this->expect_in_order();
    }

    TEST_F(method_tests, rebalance__every_chain) {
        expect_chain_rebalances(0, 1);
        expect_chain_rebalances(0, 2);
        expect_chain_rebalances(2, 0);
        expect_chain_rebalances(2, 1);
    }

    TEST_F(method_tests, rebalance__balanced_child) {
        // This happens only when erasing: `d` loses `e`, and `b` has two
        // equally tall subtrees. Its right one moves across to `d`.
        this->a = node_base(&this->b, nullptr, nullptr);
        this->c = node_base(&this->b, nullptr, nullptr);
        this->b = node_base(&this->d, &this->a, &this->c, 2);
        this->d = node_base(&this->sentinel, &this->b, nullptr, 3);

        EXPECT_EQ(this->d.rebalance(), &this->b);
        EXPECT_EQ(
            this->b,
            node_base(&this->sentinel, &this->a, &this->d, 3)
        );
        EXPECT_EQ(this->d, node_base(&this->b, &this->c, nullptr, 2));
    }

    TEST_F(method_tests, rebalance__already_balanced) {
        this->c.height = 9;

        EXPECT_EQ(this->c.rebalance(), &this->c);
        EXPECT_EQ(this->c, node_base(&this->a, &this->b, nullptr, 2));
    }
} // namespace containers::detail::avl_tree::node_base_testing
