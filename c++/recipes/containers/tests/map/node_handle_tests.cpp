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
#include <containers/map.hpp>

namespace containers::detail::map::node_handle_testing {
    namespace {
        // ── Type Aliases ────────────────────────────────────────────────────
        // Only a map can make a handle that has a node.
        using string_map = containers::map<std::string, std::string>;

        using handle = string_map::node_type;

        using pointer_map =
            containers::map<int, std::shared_ptr<int>>;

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
        string_map values{{"a", "x"}};
        handle src_node = values.extract(values.begin());
        const std::string* const element = &src_node.mapped();
        const handle node = std::move(src_node);

        EXPECT_EQ(&node.mapped(), element);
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
            pointer_map values{{1, value}};
            const auto node = values.extract(values.begin());

            EXPECT_EQ(value.use_count(), 2);
        }

        EXPECT_EQ(value.use_count(), 1);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, move_assignment__frees_old_node) {
        const auto first = std::make_shared<int>(1);
        const auto second = std::make_shared<int>(2);
        pointer_map values{{1, first}, {2, second}};
        auto lhs = values.extract(1);
        auto rhs = values.extract(2);

        lhs = std::move(rhs);

        EXPECT_EQ(first.use_count(), 1);
        EXPECT_EQ(lhs.mapped(), second);
        EXPECT_TRUE(rhs.empty());

        auto& self = lhs;
        lhs = std::move(self);

        EXPECT_EQ(lhs.mapped(), second);

        lhs = pointer_map::node_type();

        EXPECT_TRUE(lhs.empty());
        EXPECT_EQ(second.use_count(), 1);
    }

    TEST_F(operator_tests, move_assignment__unassignable_allocator) {
        // `polymorphic_allocator` can't be assigned, and the two nodes come
        // from different resources.
        std::pmr::monotonic_buffer_resource first;
        std::pmr::monotonic_buffer_resource second;
        containers::pmr::map<int, int> lhs_map({{1, 1}}, &first);
        containers::pmr::map<int, int> rhs_map({{2, 2}}, &second);
        auto lhs = lhs_map.extract(1);

        lhs = rhs_map.extract(2);

        EXPECT_EQ(lhs.key(), 2);
        EXPECT_EQ(lhs.get_allocator().resource(), &second);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, key_and_mapped__can_be_changed) {
        string_map values{{"a", "x"}};
        const handle node = values.extract("a");

        node.key() = "b";
        node.mapped() = "y";

        EXPECT_EQ(node.key(), "b");
        EXPECT_EQ(node.try_key()->get(), "b");
        EXPECT_EQ(node.mapped(), "y");
        EXPECT_EQ(node.try_mapped()->get(), "y");
        EXPECT_TRUE(node);
    }

    TEST_F(method_tests, key_and_mapped__empty) {
        const handle node;

        EXPECT_THROW(std::ignore = node.key(), std::runtime_error);
        EXPECT_THROW(std::ignore = node.mapped(), std::runtime_error);
        EXPECT_THROW(
            std::ignore = node.get_allocator(),
            std::bad_optional_access
        );
        EXPECT_FALSE(node.try_key().has_value());
        EXPECT_FALSE(node.try_mapped().has_value());
    }

    TEST_F(method_tests, swap) {
        string_map values{{"a", "x"}, {"b", "y"}};
        handle lhs = values.extract("a");
        handle rhs = values.extract("b");

        lhs.swap(rhs);

        EXPECT_EQ(lhs.key(), "b");
        EXPECT_EQ(rhs.key(), "a");

        handle empty;
        swap(lhs, empty);

        EXPECT_TRUE(lhs.empty());
        EXPECT_EQ(empty.key(), "b");

        empty.swap(empty);

        EXPECT_EQ(empty.key(), "b");
    }
} // namespace containers::detail::map::node_handle_testing
