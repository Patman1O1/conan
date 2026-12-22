#ifndef COLLECTIONS_DETAIL_FORWARD_LIST_NODE_HPP
#define COLLECTIONS_DETAIL_FORWARD_LIST_NODE_HPP

// ISO C++ Includes
#include <type_traits>

// Local Includes
#include "collections/detail/forward_list/node_base.hpp"

namespace collections::detail::forward_list {
    template<typename T>
    struct node : public node_base {
        using value_type = T;

        value_type value;

        constexpr node() noexcept(
            std::is_nothrow_default_constructible_v<value_type>
        ) = default;

        constexpr node(const struct node&) noexcept(
            std::is_nothrow_copy_constructible_v<value_type>
        ) = default;

        constexpr node(struct node&&) noexcept(
            std::is_nothrow_move_constructible_v<value_type>
        ) = default;

        constexpr ~node() noexcept(
            std::is_nothrow_destructible_v<value_type>
        ) = default;

        constexpr auto operator=(const struct node&) noexcept(
            std::is_nothrow_copy_assignable_v<value_type>
        ) -> struct node_base& = default;

        constexpr auto operator=(struct node&&) noexcept(
            std::is_nothrow_move_assignable_v<value_type>
        ) -> struct node_base& = default;

        [[nodiscard]]
        friend constexpr auto operator==(
            const struct node& lhs,
            const struct node& rhs
        ) noexcept(noexcept(lhs == rhs)) -> bool = default;
    };
} // namespace collections::detail::forward_list

#endif // #ifndef COLLECTIONS_DETAIL_FORWARD_LIST_NODE_HPP
