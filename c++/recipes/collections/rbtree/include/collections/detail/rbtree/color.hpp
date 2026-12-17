#ifndef COLLECTIONS_DETAIL_RBTREE_COLOR_HPP
#define COLLECTIONS_DETAIL_RBTREE_COLOR_HPP

// ISO C Includes
#include <cstdint>

namespace collections::detail::rbtree {
    // ── `enum class color` Definition ───────────────────────────────────────
    enum class color : std::uint8_t {
        // ── Constants ───────────────────────────────────────────────────────
        black,
        red 
    };
} // namespace collections::detail::rbtree

#endif // #ifndef COLLECTIONS_DETAIL_RBTREE_COLOR_HPP
