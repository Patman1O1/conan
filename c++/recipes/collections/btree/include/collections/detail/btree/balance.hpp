#ifndef COLLECTIONS_DETAIL_BTREE_BALANCE_HPP
#define COLLECTIONS_DETAIL_BTREE_BALANCE_HPP

// ISO C Includes
#include <cstdint>

namespace collections::detail::btree {
    // ── `enum class balance` Definition ─────────────────────────────────────
    enum class balance : std::uint8_t {
        // ── Constants ───────────────────────────────────────────────────────
        avl,
        none,
        red_black
    };
} // namespace collections::detail::btree

#endif // #ifndef COLLECTIONS_DETAIL_BALANCE_HPP
