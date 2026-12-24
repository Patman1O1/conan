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
        static constexpr auto construct_handle(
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
        void expect_move_constructor_steals(const T& value) {
            node_handle<T> src = forward_list<T>::construct_handle(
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

        template<typename T>
        void expect_move_assignment_steals(const T& value) {
            node_handle<T> src = forward_list<T>::construct_handle(value);
            node_handle<T> dst;

            // Test before move
            EXPECT_FALSE(src.empty());
            EXPECT_TRUE(dst.empty());

            EXPECT_NE(src.try_get_allocator(), std::nullopt);
            EXPECT_EQ(dst.try_get_allocator(), std::nullopt);

            EXPECT_EQ(src.value(), value);
            EXPECT_THROW(static_cast<void>(dst.value()), std::runtime_error);

            dst = std::move(src);

            // Test after move
            EXPECT_TRUE(src.empty());
            EXPECT_FALSE(dst.empty());

            EXPECT_EQ(src.try_get_allocator(), std::nullopt);
            EXPECT_NE(dst.try_get_allocator(), std::nullopt);

            EXPECT_THROW(static_cast<void>(src.value()), std::runtime_error);
            EXPECT_EQ(dst.value(), value);
        }

        template<typename T>
        void expect_swap_exchanges(const T& first, const T& second) {
            node_handle<T> lhs = forward_list<T>::construct_handle(first);
            node_handle<T> rhs = forward_list<T>::construct_handle(second);

            const T* const lhs_address = std::addressof(lhs.value());
            const T* const rhs_address = std::addressof(rhs.value());

            lhs.swap(rhs);

            EXPECT_EQ(lhs.value(), second);
            EXPECT_EQ(rhs.value(), first);

            // Nodes should change owners, not have their values copied
            EXPECT_EQ(std::addressof(lhs.value()), rhs_address);
            EXPECT_EQ(std::addressof(rhs.value()), lhs_address);

            EXPECT_NE(lhs.try_get_allocator(), std::nullopt);
            EXPECT_NE(rhs.try_get_allocator(), std::nullopt);
        }

        template<typename T>
        void expect_swap_transfers(const T& value) {
            node_handle<T> full = forward_list<T>::construct_handle(value);
            node_handle<T> empty;

            // Non-empty on the left
            full.swap(empty);

            EXPECT_TRUE(full.empty());
            EXPECT_EQ(full.try_get_allocator(), std::nullopt);
            ASSERT_FALSE(empty.empty());
            EXPECT_EQ(empty.value(), value);
            EXPECT_NE(empty.try_get_allocator(), std::nullopt);

            // Empty on the left
            full.swap(empty);

            EXPECT_TRUE(empty.empty());
            EXPECT_EQ(empty.try_get_allocator(), std::nullopt);
            ASSERT_FALSE(full.empty());
            EXPECT_EQ(full.value(), value);
            EXPECT_NE(full.try_get_allocator(), std::nullopt);
        }

        constexpr auto swap_works_at_compile_time() -> bool {
            auto lhs = forward_list<int>::construct_handle(1);
            auto rhs = forward_list<int>::construct_handle(2);
            swap(lhs, rhs);
            return lhs.value() == 2 && rhs.value() == 1;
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
        static_assert(std::is_move_constructible_v<node_handle<int>>);

        static_assert(std::is_move_constructible_v<node_handle<double>>);

        static_assert(
            std::is_move_constructible_v<node_handle<std::string>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_is_not_trivial) {
        static_assert(
            !std::is_trivially_move_constructible_v<node_handle<int>>
        );

        static_assert(
            !std::is_trivially_move_constructible_v<node_handle<double>>
        );

        static_assert(
            !std::is_trivially_move_constructible_v<
                node_handle<std::string>
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_is_nothrow) {
        static_assert(std::is_nothrow_move_constructible_v<node_handle<int>>);

        static_assert(
            std::is_nothrow_move_constructible_v<node_handle<double>>
        );

        static_assert(
            std::is_nothrow_move_constructible_v<
                node_handle<std::string>
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_steals_resources) {
        expect_move_constructor_steals<int>(101);
        expect_move_constructor_steals<double>(3.14);
        expect_move_constructor_steals<std::string>(std::string("hello"));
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
    TEST_F(operator_tests, copy_assignment_is_not_copy_assignable) {
        static_assert(!std::is_copy_assignable_v<node_handle<int>>);

        static_assert(!std::is_copy_assignable_v<node_handle<double>>);

        static_assert(!std::is_copy_assignable_v<node_handle<std::string>>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment_is_move_assignable) {
        static_assert(std::is_move_assignable_v<node_handle<int>>);

        static_assert(std::is_move_assignable_v<node_handle<double>>);

        static_assert(std::is_move_assignable_v<node_handle<std::string>>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment_is_not_trivial) {
        static_assert(!std::is_trivially_move_assignable_v<node_handle<int>>);

        static_assert(
            !std::is_trivially_move_assignable_v<node_handle<double>>
        );

        static_assert(
            !std::is_trivially_move_assignable_v<node_handle<std::string>>
        );

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment_is_nothrow) {
        static_assert(std::is_nothrow_move_assignable_v<node_handle<int>>);

        static_assert(std::is_nothrow_move_assignable_v<node_handle<double>>);

        static_assert(
            std::is_nothrow_move_assignable_v<node_handle<std::string>>
        );

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment_steals_resources) {
        expect_move_assignment_steals<int>(101);
        expect_move_assignment_steals<double>(3.14);
        expect_move_assignment_steals<std::string>(std::string("hello"));
        SUCCEED();
    }

    TEST_F(operator_tests, bool_operator_non_empty_nodes) {
        static_assert(forward_list<int>::construct_handle(101));

        static_assert(forward_list<double>::construct_handle(3.14));

        static_assert(
            forward_list<std::string>::construct_handle(std::string("hello"))
        );

        SUCCEED();
    }

    TEST_F(operator_tests, bool_operator_empty_nodes) {
        static_assert(!node_handle<int>{});

        static_assert(!node_handle<double>{});

        static_assert(!node_handle<std::string>{});

        SUCCEED();
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, empty_true_cases) {
        static_assert(node_handle<int>{}.empty());

        static_assert(node_handle<double>{}.empty());

        static_assert(node_handle<std::string>{}.empty());

        SUCCEED();
    }

    TEST_F(method_tests, empty_false_cases) {
        static_assert(!forward_list<int>::construct_handle(101).empty());

        static_assert(!forward_list<double>::construct_handle(3.14).empty());

        static_assert(
            !forward_list<std::string>::construct_handle(
                std::string("hello")
            ).empty()
        );

        SUCCEED();
    }

    TEST_F(method_tests, try_get_allocator_non_nullopt_values) {
        static_assert(
            forward_list<int>::construct_handle(101).try_get_allocator() \
            != std::nullopt
        );

        static_assert(
            forward_list<double>::construct_handle(3.14).try_get_allocator() \
            != std::nullopt
        );

        static_assert(
            forward_list<std::string>::construct_handle(
                std::string("hello")
            ).try_get_allocator() \
            != std::nullopt
        );

        SUCCEED();
    }

    TEST_F(method_tests, try_get_allocator_nullopt_values) {
        static_assert(node_handle<int>{}.try_get_allocator() == std::nullopt);

        static_assert(
            node_handle<double>{}.try_get_allocator() == std::nullopt
        );

        static_assert(
            node_handle<std::string>{}.try_get_allocator() == std::nullopt
        );

        SUCCEED();
    }

    TEST_F(method_tests, get_allocator_non_empty_nodes) {
        EXPECT_NO_THROW(
            static_cast<void>(
                forward_list<int>::construct_handle(101).get_allocator()
            )
        );

        EXPECT_NO_THROW(
            static_cast<void>(
                forward_list<double>::construct_handle(3.14).get_allocator()
            )
        );

        EXPECT_NO_THROW(
            static_cast<void>(
                forward_list<std::string>::construct_handle(
                    std::string("hello")
                ).get_allocator()
            )
        );
    }

    TEST_F(method_tests, get_allocator_empty_nodes) {
        EXPECT_THROW(
            static_cast<void>(node_handle<int>{}.get_allocator()),
            std::bad_optional_access
        );

        EXPECT_THROW(
            static_cast<void>(node_handle<double>{}.get_allocator()),
            std::bad_optional_access
        );

        EXPECT_THROW(
            static_cast<void>(node_handle<std::string>{}.get_allocator()),
            std::bad_optional_access
        );
    }

    TEST_F(method_tests, try_value_non_nullopt_values) {
        static_assert(
            forward_list<int>::construct_handle(101).try_value() \
            != std::nullopt
        );

        static_assert(
            forward_list<double>::construct_handle(3.14).try_value() \
            != std::nullopt
        );

        static_assert(
            forward_list<std::string>::construct_handle(
                std::string("hello")
            ).try_value() \
            != std::nullopt
        );

        SUCCEED();
    }

    TEST_F(method_tests, try_value_nullopt_values) {
        static_assert(node_handle<int>{}.try_value() == std::nullopt);

        static_assert(node_handle<double>{}.try_value() == std::nullopt);

        static_assert(node_handle<std::string>{}.try_value() == std::nullopt);

        SUCCEED();
    }

    TEST_F(method_tests, value_non_empty_nodes) {
        EXPECT_NO_THROW(
            static_cast<void>(
                forward_list<int>::construct_handle(101).value()
            )
        );

        EXPECT_NO_THROW(
            static_cast<void>(
                forward_list<double>::construct_handle(3.14).value()
            )
        );

        EXPECT_NO_THROW(
            static_cast<void>(
                forward_list<std::string>::construct_handle(
                    std::string("hello")
                ).value()
            )
        );
    }

    TEST_F(method_tests, value_empty_nodes) {
        EXPECT_THROW(
            static_cast<void>(node_handle<int>{}.value()),
            std::runtime_error
        );

        EXPECT_THROW(
            static_cast<void>(node_handle<double>{}.value()),
            std::runtime_error
        );

        EXPECT_THROW(
            static_cast<void>(node_handle<std::string>{}.value()),
            std::runtime_error
        );
    }

    TEST_F(method_tests, swap_is_nothrow) {
        static_assert(std::is_nothrow_swappable_v<node_handle<int>>);
        static_assert(std::is_nothrow_swappable_v<node_handle<std::string>>);

        SUCCEED();
    }

    TEST_F(method_tests, swap_non_empty_nodes) {
        expect_swap_exchanges<int>(101, 202);
        expect_swap_exchanges<double>(3.14, 2.71);
        expect_swap_exchanges<std::string>("hello", "world");

        SUCCEED();
    }

    TEST_F(method_tests, swap_with_empty_node) {
        expect_swap_transfers<int>(101);
        expect_swap_transfers<double>(3.14);
        expect_swap_transfers<std::string>("hello");

        SUCCEED();
    }

    TEST_F(method_tests, swap_empty_nodes) {
        node_handle<int> lhs;
        node_handle<int> rhs;

        lhs.swap(rhs);

        EXPECT_TRUE(lhs.empty());
        EXPECT_TRUE(rhs.empty());
        EXPECT_EQ(lhs.try_get_allocator(), std::nullopt);
        EXPECT_EQ(rhs.try_get_allocator(), std::nullopt);
    }

    TEST_F(method_tests, swap_with_self) {
        auto node = forward_list<int>::construct_handle(101);

        node.swap(node);

        ASSERT_FALSE(node.empty());
        EXPECT_EQ(node.value(), 101);
    }

    TEST_F(method_tests, non_member_swap) {
        auto lhs = forward_list<int>::construct_handle(101);
        auto rhs = forward_list<int>::construct_handle(202);

        using std::swap;
        swap(lhs, rhs);

        EXPECT_EQ(lhs.value(), 202);
        EXPECT_EQ(rhs.value(), 101);
    }

    TEST_F(method_tests, swap_is_constexpr) {
        static_assert(swap_works_at_compile_time());

        SUCCEED();
    }
} // namespace collections::detail::forward_list::node_handle_testing
