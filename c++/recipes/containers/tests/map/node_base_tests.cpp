// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <array>
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/map/node_base.hpp"

namespace containers::detail::map::node_base_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using map::node_base;
    using map::node_color;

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
        // `c` and `e` are red, which breaks no rule, but the paths to `a`'s
        // null links have different numbers of black nodes.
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
                             c(&a, &b, nullptr, node_color::red),
                             d(&sentinel, &a, &e),
                             e(
                                 &d,
                                 nullptr,
                                 nullptr,
                                 node_color::red
                             ) {}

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

        // A tree of nodes in an array, which are in the same order as their
        // indexes. It has no values, and only what's needed to test
        // rebalancing.
        template<std::size_t N>
        struct index_tree {
            // ── Fields ──────────────────────────────────────────────────────
            struct node_base sentinel;

            std::array<struct node_base, N> nodes;

            // ── Methods ─────────────────────────────────────────────────────
            void insert(const std::size_t index) {
                struct node_base* const node = &this->nodes.at(index);
                struct node_base* parent = &this->sentinel;
                struct node_base** link = &this->sentinel.left;
                while (*link != nullptr) {
                    parent = *link;
                    link = node < parent ? &parent->left : &parent->right;
                }
                *link = node;
                node->parent = parent;
                node->rebalance_inserted();
            }

            // Takes out a node with at most one child.
            void erase(const std::size_t index) {
                struct node_base* const node = &this->nodes.at(index);
                struct node_base* const parent = node->parent;
                struct node_base* const child =
                    node->has_left() ? node->left : node->right;
                const node_color color = node->color;
                node->replace_with(child);
                *node = node_base();
                if (color == node_color::black) {
                    parent->rebalance_erased(child);
                }
            }

            // Expects the subtree under `node` to follow the rules, and
            // returns how many black nodes each path down from it has.
            auto expect_balanced(struct node_base* const node) -> int {
                if (node == nullptr) {
                    return 0;
                }

                const bool is_red = node->color == node_color::red;
                for (
                    struct node_base* const child : {node->left, node->right}
                ) {
                    if (child != nullptr) {
                        EXPECT_EQ(child->parent, node);
                        EXPECT_FALSE(is_red && node_base::is_red(child));
                    }
                }

                const int left = this->expect_balanced(node->left);
                const int right = this->expect_balanced(node->right);
                EXPECT_EQ(left, right);
                return left + (is_red ? 0 : 1);
            }

            // Expects a balanced tree of `size` nodes, in order.
            void expect_valid(const std::size_t size) {
                EXPECT_EQ(this->sentinel.color, node_color::black);
                struct node_base* const root = this->sentinel.left;
                if (root == nullptr) {
                    EXPECT_EQ(size, 0u);
                    return;
                }

                EXPECT_EQ(root->parent, &this->sentinel);
                EXPECT_EQ(root->color, node_color::black);
                this->expect_balanced(root);

                std::size_t count = 0;
                struct node_base* node = root->min();
                while (node != &this->sentinel) {
                    struct node_base* const following = node->next();
                    if (following != &this->sentinel) {
                        EXPECT_LT(node, following);
                    }
                    node = following;
                    ++count;
                }
                EXPECT_EQ(count, size);
            }
        };
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__has_no_links) {
        constexpr struct node_base node;

        static_assert(node.parent == nullptr);
        static_assert(node.left == nullptr);
        static_assert(node.right == nullptr);
        static_assert(node.color == node_color::black);
        static_assert(std::is_nothrow_default_constructible_v<node_base>);

        SUCCEED();
    }

    TEST_F(constructor_tests, links_constructor__sets_links) {
        struct node_base parent;
        struct node_base left;
        struct node_base right;
        const struct node_base node(
            &parent,
            &left,
            &right,
            node_color::red
        );

        EXPECT_EQ(node.parent, &parent);
        EXPECT_EQ(node.left, &left);
        EXPECT_EQ(node.right, &right);
        EXPECT_EQ(node.color, node_color::red);
        EXPECT_EQ(
            node_base(&parent, nullptr, nullptr).color,
            node_color::black
        );
    }

    TEST_F(constructor_tests, copy_and_move_constructors) {
        struct node_base other;
        struct node_base src_node(
            &other,
            &other,
            &other,
            node_color::red
        );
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
        struct node_base src_node(
            &other,
            nullptr,
            &other,
            node_color::red
        );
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
        EXPECT_NE(
            node,
            node_base(nullptr, nullptr, nullptr, node_color::red)
        );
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
        EXPECT_TRUE(node_base::is_red(&this->c));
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
        this->a.rotate_left();

        EXPECT_EQ(this->a, node_base(&this->c, nullptr, &this->b));
        EXPECT_EQ(this->b.parent, &this->a);
        EXPECT_EQ(this->c.parent, &this->d);
        EXPECT_EQ(this->d.left, &this->c);
        EXPECT_EQ(this->c.color, node_color::red);
        this->expect_in_order();
    }

    TEST_F(method_tests, rotate_right) {
        this->d.rotate_right();

        EXPECT_EQ(this->sentinel.left, &this->a);
        EXPECT_EQ(this->a.parent, &this->sentinel);
        EXPECT_EQ(this->d, node_base(&this->a, &this->c, &this->e));
        EXPECT_EQ(this->c.parent, &this->d);
        this->expect_in_order();
    }

    TEST_F(method_tests, rebalance_inserted__every_order) {
        std::array<std::size_t, 7> order{0, 1, 2, 3, 4, 5, 6};
        do {
            index_tree<7> tree;
            std::size_t size = 0;
            for (const std::size_t index : order) {
                tree.insert(index);
                tree.expect_valid(++size);
            }
        } while (std::ranges::next_permutation(order).found);
    }

    TEST_F(method_tests, rebalance_erased__every_node) {
        // Different orders of insertion color the same nodes differently.
        constexpr std::size_t size = 32;
        for (std::size_t step = 1; step < size; step += 2) {
            for (std::size_t first = 0; first < size; ++first) {
                index_tree<size> tree;
                for (std::size_t i = 0; i < size; ++i) {
                    tree.insert(i * step % size);
                }

                // Take out nodes until none are left, trying each in turn.
                std::size_t left = size;
                for (std::size_t i = first; left > 0; i = (i + step) % size) {
                    const struct node_base& node = tree.nodes.at(i);
                    if (
                        node.has_parent() &&
                        !(node.has_left() && node.has_right())
                    ) {
                        tree.erase(i);
                        tree.expect_valid(--left);
                    }
                }
            }
        }
    }
} // namespace containers::detail::map::node_base_testing
