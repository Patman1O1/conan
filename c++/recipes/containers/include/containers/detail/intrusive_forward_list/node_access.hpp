#ifndef CONTAINERS_DETAIL_INTRUSIVE_FORWARD_LIST_NODE_ACCESS_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_FORWARD_LIST_NODE_ACCESS_HPP

// ISO C++ Includes
#include <concepts>
#include <memory>

// Local Includes
#include "containers/intrusive_forward_list_hook.hpp"

namespace containers::detail::intrusive_forward_list {
    // ── `struct node_access` Definition ─────────────────────────────────────
    // Converts between an element and its hook, which is its node in a list.
    template<typename T, typename Tag>
    struct node_access {
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        using hook_type = containers::intrusive_forward_list_hook<Tag>;

        // ── Static Methods ──────────────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto to_node(
            value_type& value
        ) noexcept -> hook_type* {
            // Checked here and not in the list, whose `T` may be incomplete.
            static_assert(
                std::derived_from<value_type, hook_type>,
                "containers::intrusive_forward_list: T must publicly inherit "
                "intrusive_forward_list_hook<Tag>"
            );
            return static_cast<hook_type*>(std::addressof(value));
        }

        // `node` must be in an element, so not the start of a list.
        [[nodiscard]]
        static constexpr auto to_value(
            hook_type* const node
        ) noexcept -> value_type& {
            return static_cast<value_type&>(*node);
        }
    };
} // namespace containers::detail::intrusive_forward_list

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_FORWARD_LIST_NODE_ACCESS_HPP
