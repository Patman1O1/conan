// ISO C Includes

// ISO C++ Includes
#include <memory>
#include <memory_resource>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include <containers/binary_search_tree.hpp>

namespace containers::detail::binary_search_tree::node_handle_testing {
    namespace {
        // ── Type Aliases ────────────────────────────────────────────────────
        // Only a tree can make a handle that has a node.
        using string_tree = containers::binary_search_tree<std::string>;

        using handle = string_tree::node_type;

        using pointer_tree =
            containers::binary_search_tree<std::shared_ptr<int>>;

        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_empty) {
        const handle node;

        EXPECT_TRUE(node.empty());
        EXPECT_FALSE(node);
        EXPECT_EQ(node.try_get_allocator(), std::nullopt);
        static_assert(std::is_nothrow_default_constructible_v<handle>);
    }

    TEST_F(constructor_tests, move_constructor__takes_node) {
        string_tree tree{"a"};
        handle src_node = tree.extract(tree.begin());
        const std::string* const element = &src_node.value();
        const handle node = std::move(src_node);

        EXPECT_EQ(&node.value(), element);
        EXPECT_TRUE(src_node.empty());
        EXPECT_FALSE(src_node.try_get_allocator().has_value());
        static_assert(!std::is_copy_constructible_v<handle>);
        static_assert(!std::is_copy_assignable_v<handle>);
        static_assert(std::is_nothrow_move_constructible_v<handle>);
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, destroys_value) {
        const auto value = std::make_shared<int>(1);

        {
            pointer_tree tree{value};
            const auto node = tree.extract(tree.begin());

            EXPECT_EQ(value.use_count(), 2);
        }

        EXPECT_EQ(value.use_count(), 1);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, move_assignment__frees_old_node) {
        const auto first = std::make_shared<int>(1);
        const auto second = std::make_shared<int>(2);
        pointer_tree tree{first, second};
        auto lhs = tree.extract(first);
        auto rhs = tree.extract(second);

        lhs = std::move(rhs);

        EXPECT_EQ(first.use_count(), 1);
        EXPECT_EQ(lhs.value(), second);
        EXPECT_TRUE(rhs.empty());

        auto& self = lhs;
        lhs = std::move(self);

        EXPECT_EQ(lhs.value(), second);

        lhs = pointer_tree::node_type();

        EXPECT_TRUE(lhs.empty());
        EXPECT_EQ(second.use_count(), 1);
    }

    TEST_F(operator_tests, move_assignment__unassignable_allocator) {
        // `polymorphic_allocator` can't be assigned, and the two nodes come
        // from different resources.
        std::pmr::monotonic_buffer_resource first;
        std::pmr::monotonic_buffer_resource second;
        containers::pmr::binary_search_tree<int> lhs_tree({1}, &first);
        containers::pmr::binary_search_tree<int> rhs_tree({2}, &second);
        auto lhs = lhs_tree.extract(1);

        lhs = rhs_tree.extract(2);

        EXPECT_EQ(lhs.value(), 2);
        EXPECT_EQ(lhs.get_allocator().resource(), &second);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, value__can_be_changed) {
        string_tree tree{"a"};
        const handle node = tree.extract("a");

        node.value() = "b";

        EXPECT_EQ(node.value(), "b");
        EXPECT_EQ(node.try_value()->get(), "b");
        EXPECT_TRUE(node);
    }

    TEST_F(method_tests, value__empty) {
        const handle node;

        EXPECT_THROW(std::ignore = node.value(), std::runtime_error);
        EXPECT_THROW(
            std::ignore = node.get_allocator(),
            std::bad_optional_access
        );
        EXPECT_FALSE(node.try_value().has_value());
    }

    TEST_F(method_tests, swap) {
        string_tree tree{"a", "b"};
        handle lhs = tree.extract("a");
        handle rhs = tree.extract("b");

        lhs.swap(rhs);

        EXPECT_EQ(lhs.value(), "b");
        EXPECT_EQ(rhs.value(), "a");

        handle empty;
        swap(lhs, empty);

        EXPECT_TRUE(lhs.empty());
        EXPECT_EQ(empty.value(), "b");

        empty.swap(empty);

        EXPECT_EQ(empty.value(), "b");
    }
} // namespace containers::detail::binary_search_tree::node_handle_testing
