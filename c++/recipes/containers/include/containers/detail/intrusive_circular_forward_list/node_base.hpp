#ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_FORWARD_LIST_NODE_BASE_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_FORWARD_LIST_NODE_BASE_HPP

namespace containers::detail::intrusive_circular_forward_list {
    // ── `struct node_base` Forward Declaration ──────────────────────────────
    struct node_base;

    // ── `struct links` Definition ───────────────────────────────────────────
    struct links {
        // ── Fields ──────────────────────────────────────────────────────────
        struct node_base* next = nullptr;

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto has_next() const noexcept -> bool {
            return this->next != nullptr;
        }
    };

    // ── `struct node_base` Definition ───────────────────────────────────────
    // A link to the next node. The nodes on either side point at this one's
    // address, so it can't be copied or moved.
    //
    // Elements inherit this through their hook, so it has a single member,
    // whose name is unlikely to clash with those of their other bases.
    struct node_base {
        // ── Fields ──────────────────────────────────────────────────────────
        struct links links_;

        // ── Constructors ────────────────────────────────────────────────────
        constexpr node_base() noexcept = default;

        explicit constexpr node_base(
            struct node_base* const next
        ) noexcept : links_{next} {}

        constexpr node_base(const struct node_base&) noexcept = delete;

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~node_base() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const struct node_base&
        ) noexcept -> struct node_base& = delete;
    };
} // namespace containers::detail::intrusive_circular_forward_list

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_FORWARD_LIST_NODE_BASE_HPP
