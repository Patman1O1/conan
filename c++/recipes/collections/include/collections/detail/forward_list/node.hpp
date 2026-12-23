#ifndef COLLECTIONS_DETAIL_FORWARD_LIST_NODE_HPP
#define COLLECTIONS_DETAIL_FORWARD_LIST_NODE_HPP

// ISO C++ Includes
#include <type_traits>
#include <utility>

// Local Includes
#include "collections/detail/forward_list/node_base.hpp"

namespace collections::detail::forward_list {
    // ── `struct node` Definition ────────────────────────────────────────────
    template<typename T>
    struct node : public node_base {
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        using reference = value_type&;

        using const_reference = const value_type&;

        // ── Fields ──────────────────────────────────────────────────────────
        value_type value;

        // ── Constructors ────────────────────────────────────────────────────
        constexpr node() noexcept(
            std::is_nothrow_default_constructible_v<value_type>
        ) : node_base(nullptr), value() {}

        explicit constexpr node(const_reference value) noexcept(
            std::is_copy_constructible_v<value_type>
        ) : value(value) {}

        template<typename... Args>
        requires std::is_constructible_v<value_type, Args...>
        explicit constexpr node(
            const std::in_place_t,
            Args&&... args
        ) noexcept(
            std::is_nothrow_constructible_v<value_type, Args...>
        ) : value(std::forward<Args>(args)...) {}

        constexpr node(
            const_reference value,
            struct node_base* const next
        ) noexcept(
            std::is_copy_constructible_v<value_type>
        ) : node_base(next), value(value) {}

        template<typename... Args>
        requires std::is_constructible_v<value_type, Args...>
        explicit constexpr node(
            struct node_base* const next,
            const std::in_place_t,
            Args&&... args
        ) noexcept(
            std::is_nothrow_constructible_v<value_type, Args...>
        ) : node_base(next), value(std::forward<Args>(args)...) {}

        constexpr node(const struct node&) noexcept(
            std::is_nothrow_copy_constructible_v<value_type>
        ) = default;

        constexpr node(struct node&& other) noexcept(
            std::is_nothrow_move_constructible_v<value_type>
        ) : node_base(std::exchange(other.next, nullptr)),
            value(std::move(other.value)) {}

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~node() noexcept(
            std::is_nothrow_destructible_v<value_type>
        ) = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(const struct node&) noexcept(
            std::is_nothrow_copy_assignable_v<value_type>
        ) -> struct node& = default;

        constexpr auto operator=(struct node&& other) noexcept(
            std::is_nothrow_move_assignable_v<value_type>
        ) -> struct node& {
            if (this == &other) [[unlikely]] {
                return *this;
            }

            this->next = std::exchange(other.next, nullptr);
            this->value = std::move(other.value);

            return *this;
        }

        [[nodiscard]]
        friend constexpr auto operator==(
            const struct node& lhs,
            const struct node& rhs
        ) noexcept(noexcept(lhs.value == rhs.value)) -> bool = default;
    };
} // namespace collections::detail::forward_list

#endif // #ifndef COLLECTIONS_DETAIL_FORWARD_LIST_NODE_HPP
