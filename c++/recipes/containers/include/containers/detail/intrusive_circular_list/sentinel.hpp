#ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_SENTINEL_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_SENTINEL_HPP

// Local Includes
#include "containers/detail/intrusive_circular_list/node_base.hpp"

namespace containers::detail::intrusive_circular_list {
    // ── `struct sentinel` Definition ────────────────────────────────────────
    // Closes the ring of nodes: it comes after the last element and before
    // the first one. It holds no value and is the position `end()`.
    //
    // Its `prev` is the last element's node, but its own `next` is always
    // null, and `head` leads to the first element instead. Every other node
    // in a list has a next one, which is how iterators recognize the end.
    struct sentinel : public node_base {
        // ── Fields ──────────────────────────────────────────────────────────
        // The first element's node, or this sentinel if there are no
        // elements.
        node_base* head;

        // ── Constructors ────────────────────────────────────────────────────
        constexpr sentinel() noexcept : node_base(this, nullptr), head(this) {}

        // The ring links to the sentinel's address, so it must stay in place.
        constexpr sentinel(const struct sentinel&) noexcept = delete;

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~sentinel() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const struct sentinel&
        ) noexcept -> struct sentinel& = delete;
    };

    // ── Functions ───────────────────────────────────────────────────────────
    // The node after `node`, going around the ring: after the end comes the
    // first element, or the end again if there are no elements.
    [[nodiscard]]
    constexpr auto next_around(
        node_base* const node
    ) noexcept -> node_base* {
        if (node->links_.has_next()) [[likely]] {
            return node->links_.next;
        }
        return static_cast<struct sentinel*>(node)->head;
    }
} // namespace containers::detail::intrusive_circular_list

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_SENTINEL_HPP
