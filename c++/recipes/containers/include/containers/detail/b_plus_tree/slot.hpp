#ifndef CONTAINERS_DETAIL_B_PLUS_TREE_SLOT_HPP
#define CONTAINERS_DETAIL_B_PLUS_TREE_SLOT_HPP

namespace containers::detail::b_plus_tree {
    // ── `union slot` Definition ─────────────────────────────────────────────
    // Room for one `T`, which may or may not be there. Nodes are made of
    // these, so that they can have room for more than they hold. Whoever uses
    // a slot must construct and destroy its value, and know if it has one.
    template<typename T>
    union slot {
        // ── Fields ──────────────────────────────────────────────────────────
        T value;

        // ── Constructors ────────────────────────────────────────────────────
        constexpr slot() noexcept {}

        slot(const slot&) = delete;

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~slot() noexcept {}

        // ── Operators ───────────────────────────────────────────────────────
        auto operator=(const slot&) -> slot& = delete;
    };
} // namespace containers::detail::b_plus_tree

#endif // #ifndef CONTAINERS_DETAIL_B_PLUS_TREE_SLOT_HPP
