#ifndef CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_HOOK_ACCESS_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_HOOK_ACCESS_HPP

// ISO C++ Includes
#include <concepts>
#include <memory>

// Local Includes
#include "containers/detail/intrusive_avl_tree/hook.hpp"
#include "containers/detail/intrusive_avl_tree/hook_base.hpp"

namespace containers::detail::intrusive_avl_tree {
    // ── `struct hook_access` Definition ─────────────────────────────────────
    // Converts between an element and its hook for `Tag`.
    template<typename T, typename Tag>
    struct hook_access {
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        using hook_type = intrusive_avl_tree_hook<Tag>;

        // ── Static Methods ──────────────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto to_node(
            value_type& value
        ) noexcept -> struct hook_base* {
            // Checked here, because `T` may be incomplete until it is used.
            static_assert(
                std::derived_from<value_type, hook_type>,
                "containers::intrusive_avl_tree: T must publicly inherit "
                "intrusive_avl_tree_hook<Tag>"
            );
            return static_cast<hook_type*>(std::addressof(value));
        }

        // `node` must be in an element, and not be a sentinel.
        [[nodiscard]]
        static constexpr auto to_value(
            struct hook_base* const node
        ) noexcept -> value_type& {
            return static_cast<value_type&>(static_cast<hook_type&>(*node));
        }
    };
} // namespace containers::detail::intrusive_avl_tree

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_HOOK_ACCESS_HPP
