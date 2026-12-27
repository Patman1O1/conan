#ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_NODE_BASE_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_NODE_BASE_HPP

namespace containers::detail::intrusive_circular_list {
    // ── `struct node_base` Forward Declaration ──────────────────────────────
    struct node_base;

    // ── `struct links` Definition ───────────────────────────────────────────
    // The neighbours of a node. Both are null while it is in no list.
    struct links {
        // ── Fields ──────────────────────────────────────────────────────────
        struct node_base* prev = nullptr;

        struct node_base* next = nullptr;

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto has_prev() const noexcept -> bool {
            return this->prev != nullptr;
        }

        [[nodiscard]]
        constexpr auto has_next() const noexcept -> bool {
            return this->next != nullptr;
        }
    };

    // ── `struct node_base` Definition ───────────────────────────────────────
    // Elements inherit from this through their hook, so everything is in the
    // one member `links_`: any other name could clash with a name that the
    // element's class gets from another base.
    struct node_base {
        // ── Fields ──────────────────────────────────────────────────────────
        struct links links_;

        // ── Constructors ────────────────────────────────────────────────────
        constexpr node_base() noexcept = default;

        constexpr node_base(
            struct node_base* const prev,
            struct node_base* const next
        ) noexcept : links_{prev, next} {}

        // Neighbours link to a node's address, so a copy can't take its place.
        constexpr node_base(const struct node_base&) noexcept = delete;

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~node_base() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const struct node_base&
        ) noexcept -> struct node_base& = delete;
    };
} // namespace containers::detail::intrusive_circular_list

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_NODE_BASE_HPP
