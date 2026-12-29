#ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_FORWARD_LIST_NODE_TRAITS_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_FORWARD_LIST_NODE_TRAITS_HPP

// ISO C++ Includes
#include <concepts>
#include <memory>

// Local Includes
#include "containers/detail/intrusive_circular_forward_list/node_base.hpp"
#include "containers/intrusive_circular_forward_list_hook.hpp"

namespace containers::detail::intrusive_circular_forward_list {
    // ── `struct node_traits` Definition ─────────────────────────────────────
    // Converts between an element and the node in its hook. `T` is checked
    // here and not in the list's class, so that a type can have a list of its
    // own type as a member.
    template<typename T, typename Tag>
    struct node_traits {
        // ── Type Aliases ────────────────────────────────────────────────────
        using hook_type =
            containers::intrusive_circular_forward_list_hook<Tag>;

        // ── Static Methods ──────────────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto to_node(T& element) noexcept -> node_base* {
            static_assert(
                std::derived_from<T, hook_type>,
                "containers::intrusive_circular_forward_list: T must publicly "
                "inherit intrusive_circular_forward_list_hook<Tag>"
            );
            return static_cast<node_base*>(
                static_cast<hook_type*>(std::addressof(element))
            );
        }

        // `node` must be in an element, and not in a list's sentinel.
        [[nodiscard]]
        static constexpr auto to_element(
            node_base* const node
        ) noexcept -> T& {
            static_assert(
                std::derived_from<T, hook_type>,
                "containers::intrusive_circular_forward_list: T must publicly "
                "inherit intrusive_circular_forward_list_hook<Tag>"
            );
            return static_cast<T&>(static_cast<hook_type&>(*node));
        }
    };
} // namespace containers::detail::intrusive_circular_forward_list

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_FORWARD_LIST_NODE_TRAITS_HPP
