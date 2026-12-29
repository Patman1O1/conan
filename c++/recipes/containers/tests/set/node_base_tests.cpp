// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <array>
#include <random>
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/set/node_base.hpp"

namespace containers::detail::set::node_base_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using set::node_base;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class balance_tests : public ::testing::Test {};

        // Links up this tree, whose nodes are named in order. Only `b` is red:
        //
        //         d
        //       /   \.
        //      a     e
        //       \.
        //        c
        //       /
        //      b
        //
        // It isn't balanced, but only the last tests need it to be.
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
                             b(&c, nullptr, nullptr, true),
                             c(&a, &b, nullptr),
                             d(&sentinel, &a, &e),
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

        // ── `struct checked_tree` Definition ────────────────────────────────
        // Links and unlinks nodes that are ordered by their place in an array,
        // and checks the rules that `node_base` describes.
        template<std::size_t Size>
        struct checked_tree {
            // ── Fields ──────────────────────────────────────────────────────
            struct node_base sentinel;

            std::array<struct node_base, Size> nodes;

            // ── Methods ─────────────────────────────────────────────────────
            void insert(const std::size_t index) {
                struct node_base* const node = &this->nodes.at(index);
                struct node_base* parent = &this->sentinel;
                struct node_base** link = &this->sentinel.left;
                while (*link != nullptr) {
                    parent = *link;
                    link = node < parent ? &parent->left : &parent->right;
                }
                node->parent = parent;
                *link = node;
                node->rebalance_inserted();
            }

            void erase(const std::size_t index) {
                this->nodes.at(index).unlink();
                EXPECT_EQ(this->nodes.at(index), node_base());
            }

            // Checks the subtree under `node`, whose nodes must all be within
            // `[first, last)`, and adds its size to `count`. Returns how many
            // black nodes each path down from it passes, or -1 if a rule is
            // broken.
            [[nodiscard]]
            static auto check(
                const struct node_base* const node,
                const struct node_base* const first,
                const struct node_base* const last,
                std::size_t& count
            ) -> int {
                if (node == nullptr) {
                    return 0;
                }

                ++count;
                for (const auto* const child : {node->left, node->right}) {
                    if (
                        child != nullptr &&
                        (child->parent != node || (node->red && child->red))
                    ) {
                        return -1;
                    }
                }

                const int left = check(node->left, first, node, count);
                const int right = check(node->right, node + 1, last, count);
                if (
                    node < first ||
                    node >= last ||
                    left == -1 ||
                    left != right
                ) {
                    return -1;
                }
                return left + (node->red ? 0 : 1);
            }

            // Whether this is a valid red-black tree of `size` nodes.
            [[nodiscard]]
            auto is_valid(const std::size_t size) const -> bool {
                const struct node_base* const root = this->sentinel.left;
                if (this->sentinel.red || node_base::is_red(root)) {
                    return false;
                }
                if (root != nullptr && root->parent != &this->sentinel) {
                    return false;
                }

                std::size_t count = 0;
                const struct node_base* const first = this->nodes.data();
                return check(root, first, first + Size, count) != -1 &&
                    count == size;
            }
        };
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__has_no_links) {
        constexpr struct node_base node;

        static_assert(node.parent == nullptr);
        static_assert(node.left == nullptr);
        static_assert(node.right == nullptr);
        static_assert(!node.red);
        static_assert(std::is_nothrow_default_constructible_v<node_base>);

        SUCCEED();
    }

    TEST_F(constructor_tests, links_constructor__sets_links) {
        struct node_base parent;
        struct node_base left;
        struct node_base right;
        const struct node_base node(&parent, &left, &right, true);

        EXPECT_EQ(node.parent, &parent);
        EXPECT_EQ(node.left, &left);
        EXPECT_EQ(node.right, &right);
        EXPECT_TRUE(node.red);
        EXPECT_FALSE(node_base(&parent, nullptr, nullptr).red);
    }

    TEST_F(constructor_tests, copy_and_move_constructors) {
        struct node_base other;
        struct node_base src_node(&other, &other, &other, true);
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
        struct node_base src_node(&other, nullptr, &other, true);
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
        EXPECT_NE(node, node_base(nullptr, nullptr, nullptr, true));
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

    TEST_F(method_tests, is_red) {
        EXPECT_TRUE(node_base::is_red(&this->b));
        EXPECT_FALSE(node_base::is_red(&this->a));
        EXPECT_FALSE(node_base::is_red(nullptr));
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
        this->a.red = true;

        EXPECT_EQ(this->a.rotate_left(), &this->c);
        EXPECT_EQ(this->a, node_base(&this->c, nullptr, &this->b));
        EXPECT_EQ(this->b.parent, &this->a);
        EXPECT_EQ(this->c, node_base(&this->d, &this->a, nullptr, true));
        EXPECT_EQ(this->d.left, &this->c);
        this->expect_in_order();
    }

    TEST_F(method_tests, rotate_right) {
        this->a.red = true;

        EXPECT_EQ(this->d.rotate_right(), &this->a);
        EXPECT_EQ(this->sentinel.left, &this->a);
        EXPECT_EQ(this->a, node_base(&this->sentinel, nullptr, &this->d));
        EXPECT_EQ(this->d, node_base(&this->a, &this->c, &this->e, true));
        EXPECT_EQ(this->c.parent, &this->d);
        this->expect_in_order();
    }

    // ── Balance Tests ───────────────────────────────────────────────────────
    TEST_F(balance_tests, every_small_tree) {
        // Every order of inserting six nodes, each followed by erasing them in
        // several orders, reaches every case near the root.
        constexpr std::size_t size = 6;
        std::array<std::size_t, size> order{0, 1, 2, 3, 4, 5};
        do {
            for (std::size_t start = 0; start < size; ++start) {
                checked_tree<size> tree;
                for (std::size_t i = 0; i < size; ++i) {
                    tree.insert(order.at(i));
                    ASSERT_TRUE(tree.is_valid(i + 1));
                }
                for (std::size_t i = 0; i < size; ++i) {
                    tree.erase((start + i) % size);
                    ASSERT_TRUE(tree.is_valid(size - i - 1));
                }
            }
        } while (std::ranges::next_permutation(order).found);
    }

    TEST_F(balance_tests, random_operations) {
        constexpr std::size_t size = 200;
        checked_tree<size> tree;
        std::array<bool, size> linked{};
        std::size_t count = 0;
        std::mt19937 random(1);
        for (int step = 0; step < 50'000; ++step) {
            // Lean towards inserting and then towards erasing, so that the
            // tree fills up and empties many times.
            const std::size_t index = random() % size;
            const bool insert = random() % 10 < (step / 1'000 % 2 ? 2u : 8u);
            if (insert && !linked.at(index)) {
                tree.insert(index);
                ++count;
            } else if (!insert && linked.at(index)) {
                tree.erase(index);
                --count;
            }
            linked.at(index) = insert;
            ASSERT_TRUE(tree.is_valid(count));
        }
    }
} // namespace containers::detail::set::node_base_testing
