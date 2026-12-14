// ISO C Includes
#include <cstdint>

// ISO C++ Includes
#include <array>
#include <type_traits>
#include <stack>
#include <queue>
#include <utility>

// Google Test Includes
#include <gtest/gtest.h>
#include <gmock/gmock.h>

// Local Includes
#include "collections/detail/btree/node_base.hpp"

namespace collections::detail::btree::node_base_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using collections::detail::btree::node_base;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};
        
        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class static_method_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // ── Constants ─────────────────────────────────────────────────────── 
        const auto parent_node = reinterpret_cast<struct node_base*>(
            0x746e65726170
        );

        const auto left_node = reinterpret_cast<struct node_base*>(
            0x7466656c
        );

        const auto right_node = reinterpret_cast<struct node_base*>(
            0x7468676972
        );

        const std::array nodes = {
            node_base{nullptr, nullptr, nullptr},
            node_base{parent_node, nullptr, nullptr},
            node_base{nullptr, left_node, nullptr},
            node_base{parent_node, nullptr, right_node},
            node_base{nullptr, nullptr, right_node},
            node_base{parent_node, left_node, nullptr},
            node_base{nullptr, left_node, right_node},
            node_base{parent_node, left_node, right_node}
        };

        // ── `struct sample_tree` Definition ─────────────────────────────────
        struct sample_tree {
            // ── Fields ──────────────────────────────────────────────────────
            struct node_base a;

            struct node_base b;

            struct node_base c;

            struct node_base d;

            struct node_base e;

            struct node_base f;

            struct node_base g;

            // ── Constructors ────────────────────────────────────────────────
            sample_tree() noexcept : a{&b, nullptr, nullptr},
                                     b{&d, &a, &c},
                                     c{&b, nullptr, nullptr},
                                     d{nullptr, &b, &f},
                                     e{&f, nullptr, nullptr},
                                     f{&d, &e, &g},
                                     g{&f, nullptr, nullptr} {}

            // The nodes point at each other, so a copy would point back into
            // the original tree.
            constexpr sample_tree(const struct sample_tree&) noexcept = delete;

            constexpr sample_tree(struct sample_tree&&) noexcept = delete;

            // ── Destructor ──────────────────────────────────────────────────
            constexpr ~sample_tree() noexcept = default;

            // ── Operators ───────────────────────────────────────────────────
            constexpr auto operator=(
                const struct sample_tree&
            ) noexcept -> struct sample_tree& = delete;

            constexpr auto operator=(
                struct sample_tree&&
            ) noexcept -> struct sample_tree& = delete;

            friend constexpr auto operator==(
                const struct sample_tree&,
                const struct sample_tree&
            ) noexcept -> bool = default;
        };
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_not_trivial) {
        static_assert(
            !std::is_trivially_default_constructible_v<struct node_base>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor__is_constructible) {
        static_assert(std::is_default_constructible_v<struct node_base>);

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor__is_nothrow) {
        static_assert(
            std::is_nothrow_default_constructible_v<struct node_base>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor__initializes_fields) {
        constexpr struct node_base node{};

        static_assert(node.parent == nullptr);
        static_assert(node.left == nullptr);
        static_assert(node.right == nullptr);

        SUCCEED();
    }

    TEST_F(constructor_tests, value_constructor__is_constructible) {
        static_assert(
            std::is_constructible_v<
                struct node_base,
                struct node_base*,
                struct node_base*,
                struct node_base*
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, value_constructor__initializes_fields) {
       
        const struct node_base node = {parent_node, left_node, right_node};

        EXPECT_EQ(node.parent, parent_node);
        EXPECT_EQ(node.left, left_node);
        EXPECT_EQ(node.right, right_node);
    }

    TEST_F(constructor_tests, copy_constructor__is_trivial) {
        static_assert(
            std::is_trivially_copy_constructible_v<struct node_base>
        );
        
        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor__is_constructible) {
        static_assert(
            std::is_copy_constructible_v<struct node_base>
        );
        
        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor__is_nothrow) {
        static_assert(
            std::is_nothrow_copy_constructible_v<struct node_base>
        );
        
        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__is_not_trivial) {
        static_assert(
            !std::is_trivially_move_constructible_v<struct node_base>
        );
        
        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__is_constructible) {
        static_assert(
            std::is_move_constructible_v<struct node_base>
        );
        
        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__is_nothrow) {
        static_assert(
            std::is_nothrow_move_constructible_v<struct node_base>
        );
        
        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__exchanges) {
        struct node_base src_node = {parent_node, left_node, right_node};
        const struct node_base dst_node = std::move(src_node);

        EXPECT_EQ(src_node.parent, nullptr);
        EXPECT_EQ(src_node.left, nullptr);
        EXPECT_EQ(src_node.right, nullptr);
        EXPECT_EQ(dst_node.parent, parent_node);
        EXPECT_EQ(dst_node.left, left_node);
        EXPECT_EQ(dst_node.right, right_node);
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_trivial) {
        static_assert(std::is_trivially_destructible_v<struct node_base>);
        
        SUCCEED();
    }

    TEST_F(destructor_tests, is_destructible) {
        static_assert(std::is_destructible_v<struct node_base>);
        
        SUCCEED();
    }

    TEST_F(destructor_tests, is_nothrow) {
        static_assert(std::is_nothrow_destructible_v<struct node_base>);
        
        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment__is_trivial) {
        static_assert(std::is_trivially_copy_assignable_v<struct node_base>);
        
        SUCCEED();
    }

    TEST_F(operator_tests, copy_assignment__is_assignable) {
        static_assert(std::is_copy_assignable_v<struct node_base>);
        
        SUCCEED();
    }

    TEST_F(operator_tests, copy_assignment__is_nothrow) {
        static_assert(
            std::is_nothrow_copy_assignable_v<struct node_base>
        );
        
        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment__is_not_trivial) {
        static_assert(
            !std::is_trivially_move_assignable_v<struct node_base>
        );
        
        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment__is_assignable) {
        static_assert(
            std::is_move_assignable_v<struct node_base>
        );
        
        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment__is_nothrow) {
        static_assert(
            std::is_nothrow_move_assignable_v<struct node_base>
        );
        
        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment__self_movement) {
        struct node_base node = {parent_node, left_node, right_node};
        struct node_base& node_ref = node;
        node = std::move(node_ref);

        EXPECT_EQ(node, node_ref);
    }

    TEST_F(operator_tests, move_assignment__exchanges) {
        struct node_base src_node = {parent_node, left_node, right_node};
        struct node_base dst_node;

        dst_node = std::move(src_node);

        EXPECT_EQ(src_node.parent, nullptr);
        EXPECT_EQ(src_node.left, nullptr);
        EXPECT_EQ(src_node.right, nullptr);
        EXPECT_EQ(dst_node.parent, parent_node);
        EXPECT_EQ(dst_node.left, left_node);
        EXPECT_EQ(dst_node.right, right_node);
    }

    TEST_F(operator_tests, comparison__true_cases) {
        for (const struct node_base node : nodes) {
            EXPECT_EQ(node, node);
        }
    }

    TEST_F(operator_tests, comparison__false_cases) {
        for (std::size_t i = 0; i < nodes.size(); ++i) {
            for (std::size_t j = i + 1; j < nodes.size(); ++j) {
                SCOPED_TRACE(
                    ::testing::Message() <<
                    "nodes[" << i << "] vs nodes[" << j << "]"
                );

                EXPECT_NE(nodes[i], nodes[j]);
                EXPECT_NE(nodes[j], nodes[i]);
            }
        }
    }

    // ── Static Method Tests ─────────────────────────────────────────────────
    TEST_F(static_method_tests, root__returns_self_for_root) {
        sample_tree tree;

        EXPECT_EQ(node_base::root(&tree.d), &tree.d);
    }

    TEST_F(static_method_tests, root__returns_root_for_child) {
        sample_tree tree;

        EXPECT_EQ(node_base::root(&tree.b), &tree.d);
        EXPECT_EQ(node_base::root(&tree.f), &tree.d);
    }

    TEST_F(static_method_tests, root__returns_root_for_leaf) {
        sample_tree tree;

        EXPECT_EQ(node_base::root(&tree.a), &tree.d);
        EXPECT_EQ(node_base::root(&tree.c), &tree.d);
        EXPECT_EQ(node_base::root(&tree.e), &tree.d);
        EXPECT_EQ(node_base::root(&tree.g), &tree.d);
    }

    TEST_F(static_method_tests, leftmost__returns_self_without_left) {
        sample_tree tree;

        EXPECT_EQ(node_base::leftmost(&tree.a), &tree.a);
        EXPECT_EQ(node_base::leftmost(&tree.c), &tree.c);
        EXPECT_EQ(node_base::leftmost(&tree.e), &tree.e);
        EXPECT_EQ(node_base::leftmost(&tree.g), &tree.g);
    }

    TEST_F(static_method_tests, leftmost__returns_leftmost_descendant) {
        sample_tree tree;

        EXPECT_EQ(node_base::leftmost(&tree.d), &tree.a);
        EXPECT_EQ(node_base::leftmost(&tree.b), &tree.a);
        EXPECT_EQ(node_base::leftmost(&tree.f), &tree.e);
    }

    TEST_F(static_method_tests, rightmost__returns_self_without_right) {
        sample_tree tree;

        EXPECT_EQ(node_base::rightmost(&tree.a), &tree.a);
        EXPECT_EQ(node_base::rightmost(&tree.c), &tree.c);
        EXPECT_EQ(node_base::rightmost(&tree.e), &tree.e);
        EXPECT_EQ(node_base::rightmost(&tree.g), &tree.g);
    }

    TEST_F(static_method_tests, rightmost__returns_rightmost_descendant) {
        sample_tree tree;

        EXPECT_EQ(node_base::rightmost(&tree.d), &tree.g);
        EXPECT_EQ(node_base::rightmost(&tree.b), &tree.c);
        EXPECT_EQ(node_base::rightmost(&tree.f), &tree.g);
    }

    TEST_F(static_method_tests, inorder_successor__has_right) {
        sample_tree tree;

        EXPECT_EQ(node_base::inorder_successor(&tree.b), &tree.c);
        EXPECT_EQ(node_base::inorder_successor(&tree.d), &tree.e);
        EXPECT_EQ(node_base::inorder_successor(&tree.f), &tree.g);
    }

    TEST_F(static_method_tests, inorder_successor__returns_parent) {
        sample_tree tree;

        EXPECT_EQ(node_base::inorder_successor(&tree.a), &tree.b);
        EXPECT_EQ(node_base::inorder_successor(&tree.e), &tree.f);
    }

    TEST_F(static_method_tests, inorder_successor__climbs_to_ancestor) {
        sample_tree tree;

        EXPECT_EQ(node_base::inorder_successor(&tree.c), &tree.d);
    }

    TEST_F(static_method_tests, inorder_predecessor__has_left) {
        sample_tree tree;

        EXPECT_EQ(node_base::inorder_predecessor(&tree.b), &tree.a);
        EXPECT_EQ(node_base::inorder_predecessor(&tree.d), &tree.c);
        EXPECT_EQ(node_base::inorder_predecessor(&tree.f), &tree.e);
    }

    TEST_F(static_method_tests, inorder_predecessor__returns_parent) {
        sample_tree tree;

        EXPECT_EQ(node_base::inorder_predecessor(&tree.c), &tree.b);
        EXPECT_EQ(node_base::inorder_predecessor(&tree.g), &tree.f);
    }

    TEST_F(static_method_tests, inorder_predecessor__climbs_to_ancestor) {
        sample_tree tree;

        EXPECT_EQ(node_base::inorder_predecessor(&tree.e), &tree.d);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, is_root__true_case) {
        constexpr struct node_base root;
        static_assert(root.is_root());

        SUCCEED();
    }

    TEST_F(method_tests, is_root__false_case) {
        auto root = reinterpret_cast<struct node_base*>(
            std::uintptr_t{0x400000}
        );
        const struct node_base node{root, nullptr, nullptr};

        EXPECT_FALSE(node.is_root());
    }

    TEST_F(method_tests, is_left__true_case) {
        sample_tree tree;

        EXPECT_TRUE(tree.a.is_left());
        EXPECT_TRUE(tree.b.is_left());
        EXPECT_TRUE(tree.e.is_left());
    }

    TEST_F(method_tests, is_left__false_case) {
        sample_tree tree;

        EXPECT_FALSE(tree.c.is_left());
        EXPECT_FALSE(tree.f.is_left());
        EXPECT_FALSE(tree.g.is_left());
    }

    TEST_F(method_tests, is_left__root_case) {
        constexpr struct node_base root;
        static_assert(!root.is_left());

        SUCCEED();
    }

    TEST_F(method_tests, is_right__true_case) {
        sample_tree tree;

        EXPECT_TRUE(tree.c.is_right());
        EXPECT_TRUE(tree.f.is_right());
        EXPECT_TRUE(tree.g.is_right());
    }

    TEST_F(method_tests, is_right__false_case) {
        sample_tree tree;

        EXPECT_FALSE(tree.a.is_right());
        EXPECT_FALSE(tree.b.is_right());
        EXPECT_FALSE(tree.e.is_right());
    }

    TEST_F(method_tests, is_right__root_case) {
        constexpr struct node_base root;
        static_assert(!root.is_right());

        SUCCEED();
    }

    TEST_F(method_tests, has_left__true_case) {
        const struct node_base node{nullptr, left_node, nullptr};

        EXPECT_TRUE(node.has_left());
    }

    TEST_F(method_tests, has_left__false_case) {
        constexpr struct node_base node;
        static_assert(!node.has_left());

        const struct node_base other{parent_node, nullptr, right_node};

        EXPECT_FALSE(other.has_left());
    }

    TEST_F(method_tests, has_right__true_case) {
        const struct node_base node{nullptr, nullptr, right_node};

        EXPECT_TRUE(node.has_right());
    }

    TEST_F(method_tests, has_right__false_case) {
        constexpr struct node_base node;
        static_assert(!node.has_right());

        const struct node_base other{parent_node, left_node, nullptr};

        EXPECT_FALSE(other.has_right());
    }
} // namespace collections::detail::btree::node_base_testing 
