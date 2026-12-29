// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <array>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/intrusive_avl_tree/algorithms.hpp"
#include "containers/detail/intrusive_avl_tree/hook_base.hpp"

namespace containers::detail::intrusive_avl_tree::algorithms_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using intrusive_avl_tree::algorithms;
    using intrusive_avl_tree::hook_base;
    using intrusive_avl_tree::links;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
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
        class algorithms_tests : public ::testing::Test {
        protected:
            // ── Fields ──────────────────────────────────────────────────────
            struct hook_base sentinel;

            struct hook_base a;

            struct hook_base b;

            struct hook_base c;

            struct hook_base d;

            struct hook_base e;

            // ── Constructors ────────────────────────────────────────────────
            algorithms_tests() : sentinel{{nullptr, &d, &e}},
                                 a{{&d, nullptr, &c, 3}},
                                 b{{&c, nullptr, nullptr}},
                                 c{{&a, &b, nullptr, 2}},
                                 d{{&sentinel, &a, &e, 4}},
                                 e{{&d, nullptr, nullptr}} {}

            // ── Methods ─────────────────────────────────────────────────────
            // Expects the nodes to still be in order, whatever their shape.
            void expect_in_order() {
                EXPECT_EQ(algorithms::min(this->sentinel.links_.left),
                          &this->a);
                EXPECT_EQ(algorithms::next(&this->a), &this->b);
                EXPECT_EQ(algorithms::next(&this->b), &this->c);
                EXPECT_EQ(algorithms::next(&this->c), &this->d);
                EXPECT_EQ(algorithms::next(&this->d), &this->e);
                EXPECT_EQ(algorithms::next(&this->e), &this->sentinel);
                EXPECT_EQ(algorithms::prev(&this->sentinel), &this->e);
            }
        };

        // Links up a chain of three nodes. `top` and `middle` are its first
        // two, each given as its place in the order. Every such chain must
        // rebalance to the same shape, with the second in order on top.
        void expect_chain_rebalances(const int top, const int middle) {
            struct hook_base sentinel;
            std::array<struct hook_base, 3> nodes;
            const int bottom = 3 - top - middle;

            const auto link = [&](const int parent, const int child) {
                auto& parent_node = nodes.at(static_cast<std::size_t>(parent));
                auto& child_node = nodes.at(static_cast<std::size_t>(child));
                child_node.links_.parent = &parent_node;
                if (child < parent) {
                    parent_node.links_.left = &child_node;
                } else {
                    parent_node.links_.right = &child_node;
                }
                algorithms::update_height(&parent_node);
            };

            link(middle, bottom);
            link(top, middle);
            struct hook_base& root = nodes.at(static_cast<std::size_t>(top));
            root.links_.parent = &sentinel;
            sentinel.links_.left = &root;
            sentinel.links_.right = &nodes[2];

            EXPECT_EQ(root.links_.height, 3);
            EXPECT_EQ(algorithms::rebalance(&root), &nodes[1]);
            EXPECT_EQ(sentinel.links_, links(nullptr, &nodes[1], &nodes[2]));
            EXPECT_EQ(nodes[0].links_, links(&nodes[1]));
            EXPECT_EQ(
                nodes[1].links_,
                links(&sentinel, &nodes[0], &nodes[2], 2)
            );
            EXPECT_EQ(nodes[2].links_, links(&nodes[1]));
        }
    } // namespace

    // ── Links Tests ─────────────────────────────────────────────────────────
    TEST_F(algorithms_tests, links__default_is_unlinked) {
        constexpr struct hook_base node;

        static_assert(!node.links_.has_parent());
        static_assert(!node.links_.has_left());
        static_assert(!node.links_.has_right());
        static_assert(node.links_.height == 1);

        SUCCEED();
    }

    TEST_F(algorithms_tests, links__has_links) {
        EXPECT_FALSE(this->sentinel.links_.has_parent());
        EXPECT_TRUE(this->d.links_.has_parent());
        EXPECT_TRUE(this->c.links_.has_left());
        EXPECT_FALSE(this->c.links_.has_right());
        EXPECT_FALSE(this->a.links_.has_left());
        EXPECT_TRUE(this->a.links_.has_right());
    }

    // ── Algorithm Tests ─────────────────────────────────────────────────────
    TEST_F(algorithms_tests, min_and_max) {
        EXPECT_EQ(algorithms::min(&this->d), &this->a);
        EXPECT_EQ(algorithms::max(&this->d), &this->e);
        EXPECT_EQ(algorithms::min(&this->c), &this->b);
        EXPECT_EQ(algorithms::max(&this->a), &this->c);
        EXPECT_EQ(algorithms::min(&this->b), &this->b);
        EXPECT_EQ(algorithms::max(&this->b), &this->b);
    }

    TEST_F(algorithms_tests, next__follows_order_to_sentinel) {
        this->expect_in_order();
    }

    TEST_F(algorithms_tests, prev__follows_order_to_null) {
        EXPECT_EQ(algorithms::prev(&this->sentinel), &this->e);
        EXPECT_EQ(algorithms::prev(&this->e), &this->d);
        EXPECT_EQ(algorithms::prev(&this->d), &this->c);
        EXPECT_EQ(algorithms::prev(&this->c), &this->b);
        EXPECT_EQ(algorithms::prev(&this->b), &this->a);
        EXPECT_EQ(algorithms::prev(&this->a), nullptr);

        struct hook_base empty;
        EXPECT_EQ(algorithms::prev(&empty), nullptr);
    }

    TEST_F(algorithms_tests, height_and_balance) {
        EXPECT_EQ(algorithms::height_of(nullptr), 0);
        EXPECT_EQ(algorithms::height_of(&this->c), 2);
        EXPECT_EQ(algorithms::balance(&this->b), 0);
        EXPECT_EQ(algorithms::balance(&this->a), -2);
        EXPECT_EQ(algorithms::balance(&this->d), 2);

        this->a.links_.height = 9;
        algorithms::update_height(&this->a);

        EXPECT_EQ(this->a.links_.height, 3);
    }

    TEST_F(algorithms_tests, replace) {
        // The root is the sentinel's left, even when it is the last node too.
        this->sentinel.links_.right = &this->d;
        algorithms::replace(&this->d, &this->a);

        EXPECT_EQ(this->sentinel.links_.left, &this->a);
        EXPECT_EQ(this->sentinel.links_.right, &this->d);
        EXPECT_EQ(this->a.links_.parent, &this->sentinel);

        algorithms::replace(&this->c, nullptr);

        EXPECT_EQ(this->a.links_.right, nullptr);
    }

    TEST_F(algorithms_tests, rotate_left) {
        EXPECT_EQ(algorithms::rotate_left(&this->a), &this->c);
        EXPECT_EQ(this->a.links_, links(&this->c, nullptr, &this->b, 2));
        EXPECT_EQ(this->b.links_.parent, &this->a);
        EXPECT_EQ(this->c.links_.parent, &this->d);
        EXPECT_EQ(this->d.links_.left, &this->c);
        this->expect_in_order();
    }

    TEST_F(algorithms_tests, rotate_right) {
        EXPECT_EQ(algorithms::rotate_right(&this->d), &this->a);
        EXPECT_EQ(this->sentinel.links_.left, &this->a);
        EXPECT_EQ(this->a.links_.parent, &this->sentinel);
        EXPECT_EQ(this->d.links_, links(&this->a, &this->c, &this->e, 3));
        EXPECT_EQ(this->c.links_.parent, &this->d);
        EXPECT_EQ(this->a.links_.height, 4);
        this->expect_in_order();
    }

    TEST_F(algorithms_tests, rebalance__every_chain) {
        expect_chain_rebalances(0, 1);
        expect_chain_rebalances(0, 2);
        expect_chain_rebalances(2, 0);
        expect_chain_rebalances(2, 1);
    }

    TEST_F(algorithms_tests, rebalance__balanced_child) {
        // This happens only when erasing: `d` loses `e`, and `b` has two
        // equally tall subtrees. Its right one moves across to `d`.
        this->a.links_ = {&this->b, nullptr, nullptr};
        this->c.links_ = {&this->b, nullptr, nullptr};
        this->b.links_ = {&this->d, &this->a, &this->c, 2};
        this->d.links_ = {&this->sentinel, &this->b, nullptr, 3};

        EXPECT_EQ(algorithms::rebalance(&this->d), &this->b);
        EXPECT_EQ(
            this->b.links_,
            links(&this->sentinel, &this->a, &this->d, 3)
        );
        EXPECT_EQ(this->d.links_, links(&this->b, &this->c, nullptr, 2));
    }

    TEST_F(algorithms_tests, rebalance__already_balanced) {
        this->c.links_.height = 9;

        EXPECT_EQ(algorithms::rebalance(&this->c), &this->c);
        EXPECT_EQ(this->c.links_, links(&this->a, &this->b, nullptr, 2));
    }
} // namespace containers::detail::intrusive_avl_tree::algorithms_testing
