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
#include <containers/hash_table.hpp>

namespace containers::detail::hash_table::node_handle_testing {
    namespace {
        // ── Type Aliases ────────────────────────────────────────────────────
        // Only a table can make a handle that has a node.
        using string_table = containers::hash_table<std::string>;

        using handle = string_table::node_type;

        using pointer_table =
            containers::hash_table<std::shared_ptr<int>>;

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
        string_table table{"a"};
        handle src_node = table.extract(table.begin());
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
            pointer_table table{value};
            const auto node = table.extract(table.begin());

            EXPECT_EQ(value.use_count(), 2);
        }

        EXPECT_EQ(value.use_count(), 1);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, move_assignment__frees_old_node) {
        const auto first = std::make_shared<int>(1);
        const auto second = std::make_shared<int>(2);
        pointer_table table{first, second};
        auto lhs = table.extract(first);
        auto rhs = table.extract(second);

        lhs = std::move(rhs);

        EXPECT_EQ(first.use_count(), 1);
        EXPECT_EQ(lhs.value(), second);
        EXPECT_TRUE(rhs.empty());

        auto& self = lhs;
        lhs = std::move(self);

        EXPECT_EQ(lhs.value(), second);

        lhs = pointer_table::node_type();

        EXPECT_TRUE(lhs.empty());
        EXPECT_EQ(second.use_count(), 1);
    }

    TEST_F(operator_tests, move_assignment__unassignable_allocator) {
        // `polymorphic_allocator` can't be assigned, and the two nodes come
        // from different resources.
        std::pmr::monotonic_buffer_resource first;
        std::pmr::monotonic_buffer_resource second;
        containers::pmr::hash_table<int> lhs_table({1}, &first);
        containers::pmr::hash_table<int> rhs_table({2}, &second);
        auto lhs = lhs_table.extract(1);

        lhs = rhs_table.extract(2);

        EXPECT_EQ(lhs.value(), 2);
        EXPECT_EQ(lhs.get_allocator().resource(), &second);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, value__can_be_changed) {
        string_table table{"a"};
        const handle node = table.extract("a");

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
        string_table table{"a", "b"};
        handle lhs = table.extract("a");
        handle rhs = table.extract("b");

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
} // namespace containers::detail::hash_table::node_handle_testing
