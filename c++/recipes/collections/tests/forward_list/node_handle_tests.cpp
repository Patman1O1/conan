// ISO C Includes

// ISO C++ Includes
#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "collections/detail/forward_list/node.hpp"
#include "collections/detail/forward_list/node_base.hpp"
#include "collections/detail/forward_list/node_handle.hpp"

namespace collections {
    // ── Using Declarations ──────────────────────────────────────────────────
    using detail::forward_list::node;

    using detail::forward_list::node_handle;

    // ── `class forward_list` Definition ─────────────────────────────────────
    template<typename T, typename Allocator = std::allocator<T>>
    class forward_list {
    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        using const_reference = const value_type&;

        using node_type = struct node<value_type>;

        using allocator_type = Allocator;

        using ator_traits = std::allocator_traits<allocator_type>;

        using node_allocator_type =
            ator_traits::template rebind_alloc<node_type>;

        using node_ator_traits = std::allocator_traits<node_allocator_type>;

        using node_pointer = node_ator_traits::pointer;

        using node_handle_type = node_handle<value_type, allocator_type>;

        // ── Methods ─────────────────────────────────────────────────────────
        static auto construct_handle(
            const_reference value
        ) -> node_handle_type {
            const allocator_type alloc{};
            node_allocator_type node_alloc(alloc);

            node_pointer node = node_ator_traits::allocate(node_alloc, 1);
            try {
                node_ator_traits::construct(
                    node_alloc,
                    std::to_address(node),
                    std::in_place,
                    value
                );
            } catch (...) {
                node_ator_traits::deallocate(node_alloc, node, 1);
                throw;
            }

            return node_handle_type{node, alloc};
        }
    };
} // namespace collections

namespace collections::detail::forward_list::node_handle_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using collections::forward_list;

    using detail::forward_list::node_handle;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // ── Constants ───────────────────────────────────────────────────────
        const auto dummy_node = reinterpret_cast<struct node_base*>(
            0xdeadbeef
        );

        // ── Functions ───────────────────────────────────────────────────────
        template<typename T>
        void expect_move_steals(const T& value) {
            class node_handle<T> src = forward_list<T>::construct_handle(
                value
            );

            EXPECT_FALSE(src.empty());
            EXPECT_EQ(src.value(), value);
            EXPECT_NE(src.try_get_allocator(), std::nullopt);

            const class node_handle<T> dst = std::move(src);

            EXPECT_TRUE(src.empty());
            EXPECT_EQ(src.try_get_allocator(), std::nullopt);
            EXPECT_FALSE(dst.empty());
            EXPECT_EQ(dst.value(), value);
            EXPECT_NE(dst.try_get_allocator(), std::nullopt);
        }
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor_is_constructible) {
        static_assert(std::is_default_constructible_v<node_handle<int>>);

        static_assert(
            std::is_default_constructible_v<node_handle<double>>
        );

        static_assert(
            std::is_default_constructible_v<node_handle<std::string>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor_is_not_trivial) {
        static_assert(
            !std::is_trivially_default_constructible_v<node_handle<int>>
        );

        static_assert(
            !std::is_trivially_default_constructible_v<node_handle<double>>
        );

        static_assert(
            !std::is_trivially_default_constructible_v<
                node_handle<std::string>
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor_is_nothrow) {
        static_assert(
            std::is_nothrow_default_constructible_v<node_handle<int>>
        );

        static_assert(
            std::is_nothrow_default_constructible_v<node_handle<double>>
        );

        static_assert(
            std::is_nothrow_default_constructible_v<
                node_handle<std::string>
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor_initializes_values) {
        static_assert(node_handle<int>().empty());
        static_assert(node_handle<int>().try_get_allocator() == std::nullopt);

        static_assert(node_handle<double>().empty());
        static_assert(
            node_handle<double>().try_get_allocator() == std::nullopt
        );

        static_assert(node_handle<std::string>().empty());
        static_assert(
            node_handle<std::string>().try_get_allocator() == std::nullopt
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor_is_not_constructible) {
        static_assert(!std::is_copy_constructible_v<node_handle<int>>);

        static_assert(!std::is_copy_constructible_v<node_handle<double>>);

        static_assert(!std::is_copy_constructible_v<node_handle<std::string>>);

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_is_constructible) {
        static_assert(std::is_move_constructible_v<class node_handle<int>>);

        static_assert(std::is_move_constructible_v<class node_handle<double>>);

        static_assert(
            std::is_move_constructible_v<class node_handle<std::string>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_is_not_trivial) {
        static_assert(
            !std::is_trivially_move_constructible_v<class node_handle<int>>
        );

        static_assert(
            !std::is_trivially_move_constructible_v<class node_handle<double>>
        );

        static_assert(
            !std::is_trivially_move_constructible_v<
                class node_handle<std::string>
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_is_nothrow) {
        static_assert(
            std::is_nothrow_move_constructible_v<class node_handle<int>>
        );

        static_assert(
            std::is_nothrow_move_constructible_v<class node_handle<double>>
        );

        static_assert(
            std::is_nothrow_move_constructible_v<
                class node_handle<std::string>
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_steals_resources) {
        expect_move_steals<int>(101);
        expect_move_steals<double>(3.14);
        expect_move_steals<std::string>(std::string("hello"));
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_destructible) {
        static_assert(std::is_destructible_v<node_handle<int>>);
        static_assert(std::is_destructible_v<node_handle<double>>);
        static_assert(std::is_destructible_v<node_handle<std::string>>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_not_trivial) {
        static_assert(!std::is_trivially_destructible_v<node_handle<int>>);

        static_assert(!std::is_trivially_destructible_v<node_handle<double>>);

        static_assert(
            !std::is_trivially_destructible_v<node_handle<std::string>>
        );

        SUCCEED();
    }

    TEST_F(destructor_tests, is_nothrow) {
        static_assert(std::is_nothrow_destructible_v<node_handle<int>>);

        static_assert(std::is_nothrow_destructible_v<node_handle<double>>);

        static_assert(
            std::is_nothrow_destructible_v<node_handle<std::string>>
        );

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────


    // ── Method Tests ────────────────────────────────────────────────────────

} // namespace collections::detail::forward_list::node_handle_testing
