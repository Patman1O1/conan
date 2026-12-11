#ifndef COLLECTIONS_DETAIL_BTREE_NODE_HPP
#define COLLECTIONS_DETAIL_BTREE_NODE_HPP

// ISO C++ Includes
#include <type_traits>
#include <utility>

// Local Includes
#include "collections/detail/btree/node_base.hpp"

namespace collections::detail::btree {
    template<typename T>
    struct node : public node_base {
        using value_type = T;

        struct node_base base;

        value_type value;

        constexpr node() noexcept(
            std::is_nothrow_default_constructible_v<value_type>
        ) = default;

        template<typename... Args>
        explicit constexpr node(
            const std::in_place_t,
            Args&&... args
        ) : node_base(), value(std::forward<Args>(args)...) {}

        constexpr node(const struct node&) noexcept(
            std::is_nothrow_copy_constructible_v<value_type>
        ) = default;

        constexpr node(struct node&&) noexcept(
            std::is_nothrow_move_constructible_v<value_type>
        ) = default;

        constexpr ~node() noexcept = default;

        constexpr auto operator=(const struct node&) noexcept(
            std::is_nothrow_copy_assignable_v<value_type>
        ) -> struct node& = default;

        constexpr auto operator=(struct node&&) noexcept(
            std::is_nothrow_move_assignable_v<value_type>
        ) -> struct node& = default;

        [[nodiscard]]
        constexpr auto operator==(
            const struct node& other
        ) const noexcept -> bool {
            return this->value == other.value &&
                   this->base == other.base;
        }
    };
} // namespace collections::detail::btree

#endif // #ifndef COLLECTIONS_DETAIL_BTREE_NODE_HPP
