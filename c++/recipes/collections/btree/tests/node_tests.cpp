// ISO C Includes

// ISO C++ Includes
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gtest/gtest.h>
#include <gmock/gmock.h>

// Local Includes
#include "collections/detail/btree/node.hpp"

namespace collections::detail::btree::node_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using collections::detail::btree::node;
    using collections::detail::btree::node_base;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class inheritance_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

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

        // ── Concepts ────────────────────────────────────────────────────────
        // Whether `T` can be copy-list-initialized from `Args`, which an
        // `explicit` constructor rules out.
        template<typename T, typename... Args>
        concept implicitly_constructible = requires(Args&&... args) {
            [](T) {}({std::forward<Args>(args)...});
        };

        // ── `struct sample_tree` Definition ─────────────────────────────────
        struct sample_tree {
            // ── Fields ──────────────────────────────────────────────────────
            struct node<int> a;

            struct node<int> b;

            struct node<int> c;

            // ── Constructors ────────────────────────────────────────────────
            sample_tree() noexcept : a(std::in_place, 1),
                                     b(std::in_place, 2),
                                     c(std::in_place, 3) {
                this->a.parent = &this->b;
                this->b.left = &this->a;
                this->b.right = &this->c;
                this->c.parent = &this->b;
            }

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
        };
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, value_type__is_t) {
        static_assert(std::is_same_v<node<int>::value_type, int>);
        static_assert(
            std::is_same_v<node<std::string>::value_type, std::string>
        );

        SUCCEED();
    }

    // ── Inheritance Tests ───────────────────────────────────────────────────
    TEST_F(inheritance_tests, is_derived_from_node_base) {
        static_assert(std::is_base_of_v<struct node_base, struct node<int>>);

        SUCCEED();
    }

    TEST_F(inheritance_tests, is_publicly_derived_from_node_base) {
        static_assert(
            std::is_convertible_v<struct node<int>*, struct node_base*>
        );

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_not_constructible) {
        static_assert(!std::is_default_constructible_v<struct node<int>>);

        SUCCEED();
    }

    TEST_F(constructor_tests, value_constructor__is_constructible) {
        static_assert(
            std::is_constructible_v<struct node<int>, std::in_place_t, int>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, value_constructor__is_explicit) {
        static_assert(
            !implicitly_constructible<struct node<int>, std::in_place_t, int>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, value_constructor__requires_in_place) {
        static_assert(!std::is_constructible_v<struct node<int>, int>);

        SUCCEED();
    }

    TEST_F(constructor_tests, value_constructor__initializes_fields) {
        constexpr struct node<int> node{std::in_place, 42};

        static_assert(node.parent == nullptr);
        static_assert(node.left == nullptr);
        static_assert(node.right == nullptr);
        static_assert(node.value == 42);

        SUCCEED();
    }

    TEST_F(constructor_tests, value_constructor__value_initializes) {
        constexpr struct node<int> node{std::in_place};

        static_assert(node.value == 0);

        SUCCEED();
    }

    TEST_F(constructor_tests, value_constructor__forwards_arguments) {
        const struct node<std::string> node{std::in_place, 3, 'x'};

        EXPECT_EQ(node.value, "xxx");
    }

    TEST_F(constructor_tests, value_constructor__copies_lvalues) {
        const std::string value = "value";
        const struct node<std::string> node{std::in_place, value};

        EXPECT_EQ(value, "value");
        EXPECT_EQ(node.value, "value");
    }

    TEST_F(constructor_tests, value_constructor__moves_rvalues) {
        auto value = std::make_unique<int>(42);
        const int* const address = value.get();
        const struct node<std::unique_ptr<int>> node{
            std::in_place,
            std::move(value)
        };

        EXPECT_EQ(value, nullptr);
        EXPECT_EQ(node.value.get(), address);
    }

    TEST_F(constructor_tests, copy_constructor__is_trivial) {
        static_assert(
            std::is_trivially_copy_constructible_v<struct node<int>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor__is_constructible) {
        static_assert(std::is_copy_constructible_v<struct node<int>>);

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor__is_nothrow) {
        static_assert(
            std::is_nothrow_copy_constructible_v<struct node<int>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor__is_not_constructible) {
        static_assert(
            !std::is_copy_constructible_v<struct node<std::unique_ptr<int>>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor__copies) {
        struct node<int> src_node{std::in_place, 42};
        src_node.parent = parent_node;
        src_node.left = left_node;
        src_node.right = right_node;

        const struct node<int> dst_node = src_node;

        EXPECT_EQ(src_node.parent, parent_node);
        EXPECT_EQ(src_node.left, left_node);
        EXPECT_EQ(src_node.right, right_node);
        EXPECT_EQ(src_node.value, 42);
        EXPECT_EQ(dst_node.parent, parent_node);
        EXPECT_EQ(dst_node.left, left_node);
        EXPECT_EQ(dst_node.right, right_node);
        EXPECT_EQ(dst_node.value, 42);
    }

    TEST_F(constructor_tests, move_constructor__is_not_trivial) {
        static_assert(
            !std::is_trivially_move_constructible_v<struct node<int>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__is_constructible) {
        static_assert(std::is_move_constructible_v<struct node<int>>);
        static_assert(
            std::is_move_constructible_v<struct node<std::unique_ptr<int>>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__is_nothrow) {
        static_assert(
            std::is_nothrow_move_constructible_v<struct node<int>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__exchanges) {
        auto value = std::make_unique<int>(42);
        const int* const address = value.get();
        struct node<std::unique_ptr<int>> src_node{
            std::in_place,
            std::move(value)
        };
        src_node.parent = parent_node;
        src_node.left = left_node;
        src_node.right = right_node;

        const struct node<std::unique_ptr<int>> dst_node = std::move(
            src_node
        );

        EXPECT_EQ(src_node.parent, nullptr);
        EXPECT_EQ(src_node.left, nullptr);
        EXPECT_EQ(src_node.right, nullptr);
        EXPECT_EQ(src_node.value, nullptr);
        EXPECT_EQ(dst_node.parent, parent_node);
        EXPECT_EQ(dst_node.left, left_node);
        EXPECT_EQ(dst_node.right, right_node);
        EXPECT_EQ(dst_node.value.get(), address);
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_trivial) {
        static_assert(std::is_trivially_destructible_v<struct node<int>>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_not_trivial) {
        static_assert(
            !std::is_trivially_destructible_v<struct node<std::string>>
        );

        SUCCEED();
    }

    TEST_F(destructor_tests, is_destructible) {
        static_assert(std::is_destructible_v<struct node<int>>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_nothrow) {
        static_assert(std::is_nothrow_destructible_v<struct node<int>>);

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment__is_trivial) {
        static_assert(std::is_trivially_copy_assignable_v<struct node<int>>);

        SUCCEED();
    }

    TEST_F(operator_tests, copy_assignment__is_assignable) {
        static_assert(std::is_copy_assignable_v<struct node<int>>);

        SUCCEED();
    }

    TEST_F(operator_tests, copy_assignment__is_nothrow) {
        static_assert(std::is_nothrow_copy_assignable_v<struct node<int>>);

        SUCCEED();
    }

    TEST_F(operator_tests, copy_assignment__copies) {
        struct node<int> src_node{std::in_place, 42};
        src_node.parent = parent_node;
        src_node.left = left_node;
        src_node.right = right_node;
        struct node<int> dst_node{std::in_place, 0};

        dst_node = src_node;

        EXPECT_EQ(src_node.parent, parent_node);
        EXPECT_EQ(src_node.left, left_node);
        EXPECT_EQ(src_node.right, right_node);
        EXPECT_EQ(src_node.value, 42);
        EXPECT_EQ(dst_node.parent, parent_node);
        EXPECT_EQ(dst_node.left, left_node);
        EXPECT_EQ(dst_node.right, right_node);
        EXPECT_EQ(dst_node.value, 42);
    }

    TEST_F(operator_tests, move_assignment__is_not_trivial) {
        static_assert(
            !std::is_trivially_move_assignable_v<struct node<int>>
        );

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment__is_assignable) {
        static_assert(std::is_move_assignable_v<struct node<int>>);
        static_assert(
            std::is_move_assignable_v<struct node<std::unique_ptr<int>>>
        );

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment__is_nothrow) {
        static_assert(std::is_nothrow_move_assignable_v<struct node<int>>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment__self_movement) {
        struct node<int> self_node{std::in_place, 42};
        self_node.parent = parent_node;
        self_node.left = left_node;
        self_node.right = right_node;
        struct node<int>& node_ref = self_node;

        self_node = std::move(node_ref);

        EXPECT_EQ(self_node.parent, parent_node);
        EXPECT_EQ(self_node.left, left_node);
        EXPECT_EQ(self_node.right, right_node);
        EXPECT_EQ(self_node.value, 42);
    }

    TEST_F(operator_tests, move_assignment__exchanges) {
        auto value = std::make_unique<int>(42);
        const int* const address = value.get();
        struct node<std::unique_ptr<int>> src_node{
            std::in_place,
            std::move(value)
        };
        src_node.parent = parent_node;
        src_node.left = left_node;
        src_node.right = right_node;
        struct node<std::unique_ptr<int>> dst_node{std::in_place};

        dst_node = std::move(src_node);

        EXPECT_EQ(src_node.parent, nullptr);
        EXPECT_EQ(src_node.left, nullptr);
        EXPECT_EQ(src_node.right, nullptr);
        EXPECT_EQ(src_node.value, nullptr);
        EXPECT_EQ(dst_node.parent, parent_node);
        EXPECT_EQ(dst_node.left, left_node);
        EXPECT_EQ(dst_node.right, right_node);
        EXPECT_EQ(dst_node.value.get(), address);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, is_root__true_case) {
        constexpr struct node<int> root{std::in_place, 0};
        static_assert(root.is_root());

        SUCCEED();
    }

    TEST_F(method_tests, is_root__false_case) {
        sample_tree tree;

        EXPECT_FALSE(tree.a.is_root());
        EXPECT_FALSE(tree.c.is_root());
    }

    TEST_F(method_tests, is_left__true_case) {
        sample_tree tree;

        EXPECT_TRUE(tree.a.is_left());
    }

    TEST_F(method_tests, is_right__true_case) {
        sample_tree tree;

        EXPECT_TRUE(tree.c.is_right());
    }

    TEST_F(method_tests, has_left__true_case) {
        sample_tree tree;

        EXPECT_TRUE(tree.b.has_left());
    }

    TEST_F(method_tests, has_right__true_case) {
        sample_tree tree;

        EXPECT_TRUE(tree.b.has_right());
    }

    TEST_F(method_tests, inorder_successor__reaches_value) {
        sample_tree tree;
        struct node_base* const next = node_base::inorder_successor(&tree.a);

        ASSERT_EQ(next, &tree.b);
        EXPECT_EQ(static_cast<struct node<int>*>(next)->value, 2);
    }

    TEST_F(method_tests, inorder_predecessor__reaches_value) {
        sample_tree tree;
        struct node_base* const prev = node_base::inorder_predecessor(
            &tree.c
        );

        ASSERT_EQ(prev, &tree.b);
        EXPECT_EQ(static_cast<struct node<int>*>(prev)->value, 2);
    }
} // namespace collections::detail::btree::node_testing
