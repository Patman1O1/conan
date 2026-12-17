#ifndef COLLECTIONS_DETAIL_BTREE_COLOR_HPP
#define COLLECTIONS_DETAIL_BTREE_COLOR_HPP

// ISO C Includes
#include <cstdint>

namespace collections::detail::btree {
    // ── `enum class color` Definition ───────────────────────────────────────
    enum class color : std::uint8_t {
        // ── Constants ───────────────────────────────────────────────────────
        black,
        red
    };
} // namespace collections::detail::btree

#endif // #ifndef COLLECTIONS_DETAIL_BTREE_COLOR_HPP
