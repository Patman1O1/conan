// ISO C Includes

// ISO C++ Includes
#include <array>
#include <memory>
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gtest/gtest.h>
#include <gmock/gmock.h>

// Local Includes
#include "collections/detail/btree/insert_return_type.hpp"

namespace collections::detail::btree::insert_return_type_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using collections::detail::btree::insert_return_type;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class field_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        // ── Type Aliases ────────────────────────────────────────────────────
        // An iterator and node type that are both trivial.
        using trivial_type = struct insert_return_type<const int*, int>;

        // A node type that can only be moved, as node handles can.
        using move_only_type = struct insert_return_type<
            const int*,
            std::unique_ptr<int>
        >;

        // ── Constants ───────────────────────────────────────────────────────
        constexpr std::array values = {1, 2, 3};
    } // namespace

    // ── Field Tests ─────────────────────────────────────────────────────────
    TEST_F(field_tests, position__is_iterator) {
        static_assert(
            std::is_same_v<decltype(trivial_type::position), const int*>
        );

        SUCCEED();
    }

    TEST_F(field_tests, inserted__is_bool) {
        static_assert(std::is_same_v<decltype(trivial_type::inserted), bool>);

        SUCCEED();
    }

    TEST_F(field_tests, node__is_node_type) {
        static_assert(std::is_same_v<decltype(trivial_type::node), int>);
        static_assert(
            std::is_same_v<
                decltype(move_only_type::node),
                std::unique_ptr<int>
            >
        );

        SUCCEED();
    }

    TEST_F(field_tests, structured_binding__in_order) {
        auto [position, inserted, node] = trivial_type{
            values.data() + 1,
            true,
            42
        };

        EXPECT_EQ(position, values.data() + 1);
        EXPECT_TRUE(inserted);
        EXPECT_EQ(node, 42);
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, is_aggregate) {
        static_assert(std::is_aggregate_v<trivial_type>);
        static_assert(std::is_aggregate_v<move_only_type>);

        SUCCEED();
    }

    TEST_F(constructor_tests, aggregate_initialization__initializes_fields) {
        constexpr trivial_type result{values.data(), true, 42};

        static_assert(result.position == values.data());
        static_assert(result.inserted);
        static_assert(result.node == 42);

        SUCCEED();
    }

    TEST_F(constructor_tests, designated_initialization__initializes_fields) {
        constexpr trivial_type result{
            .position = values.data() + 2,
            .inserted = false,
            .node = 7
        };

        static_assert(result.position == values.data() + 2);
        static_assert(!result.inserted);
        static_assert(result.node == 7);

        SUCCEED();
    }

    TEST_F(constructor_tests, value_initialization__zeroes_fields) {
        constexpr trivial_type result{};

        static_assert(result.position == nullptr);
        static_assert(!result.inserted);
        static_assert(result.node == 0);

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor__is_trivial) {
        static_assert(std::is_trivially_copy_constructible_v<trivial_type>);

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor__is_not_constructible) {
        static_assert(!std::is_copy_constructible_v<move_only_type>);

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__is_nothrow) {
        static_assert(std::is_nothrow_move_constructible_v<trivial_type>);
        static_assert(std::is_nothrow_move_constructible_v<move_only_type>);

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__moves_node) {
        auto node = std::make_unique<int>(42);
        const int* const address = node.get();
        move_only_type src_result{values.data(), false, std::move(node)};

        const move_only_type dst_result = std::move(src_result);

        EXPECT_EQ(src_result.node, nullptr);
        EXPECT_EQ(dst_result.position, values.data());
        EXPECT_FALSE(dst_result.inserted);
        EXPECT_EQ(dst_result.node.get(), address);
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_trivial) {
        static_assert(std::is_trivially_destructible_v<trivial_type>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_not_trivial) {
        static_assert(!std::is_trivially_destructible_v<move_only_type>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_nothrow) {
        static_assert(std::is_nothrow_destructible_v<trivial_type>);
        static_assert(std::is_nothrow_destructible_v<move_only_type>);

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment__is_trivial) {
        static_assert(std::is_trivially_copy_assignable_v<trivial_type>);

        SUCCEED();
    }

    TEST_F(operator_tests, copy_assignment__is_not_assignable) {
        static_assert(!std::is_copy_assignable_v<move_only_type>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment__moves_node) {
        auto node = std::make_unique<int>(42);
        const int* const address = node.get();
        move_only_type src_result{values.data(), false, std::move(node)};
        move_only_type dst_result{};

        dst_result = std::move(src_result);

        EXPECT_EQ(src_result.node, nullptr);
        EXPECT_EQ(dst_result.position, values.data());
        EXPECT_FALSE(dst_result.inserted);
        EXPECT_EQ(dst_result.node.get(), address);
    }
} // namespace collections::detail::btree::insert_return_type_testing
