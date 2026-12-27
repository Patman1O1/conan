#ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_HOOK_TRAITS_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_HOOK_TRAITS_HPP

// ISO C++ Includes
#include <memory>

// Local Includes
#include "containers/detail/intrusive_circular_list/hook.hpp"
#include "containers/detail/intrusive_circular_list/node_base.hpp"

namespace containers::detail::intrusive_circular_list {
    // ── `struct hook_traits` Definition ─────────────────────────────────────
    // Converts between an element and the node in its hook. Going through the
    // hook's type picks the right node when `T` has several hooks.
    //
    // These cast pointers, never references: GCC can't `delete` an element in
    // a constant expression after a reference to it was cast.
    template<typename T, typename Tag>
    struct hook_traits {
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        using hook_type = intrusive_circular_list_hook<Tag>;

        // ── Static Methods ──────────────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto to_node(
            value_type& value
        ) noexcept -> node_base* {
            return static_cast<node_base*>(
                static_cast<hook_type*>(std::addressof(value))
            );
        }

        // `node` must be in the hook of a `T`, and not be a list's sentinel.
        [[nodiscard]]
        static constexpr auto to_pointer(
            node_base* const node
        ) noexcept -> value_type* {
            return static_cast<value_type*>(static_cast<hook_type*>(node));
        }

        [[nodiscard]]
        static constexpr auto to_value(
            node_base* const node
        ) noexcept -> value_type& {
            return *to_pointer(node);
        }
    };
} // namespace containers::detail::intrusive_circular_list

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_HOOK_TRAITS_HPP
