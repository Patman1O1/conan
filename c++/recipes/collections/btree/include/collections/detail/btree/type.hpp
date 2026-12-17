#ifndef COLLECTIONS_DETAIL_BTREE_TYPE_HPP
#define COLLECTIONS_DETAIL_BTREE_TYPE_HPP

// ISO C Includes
#include <cstdint>

namespace collections::detail::btree {
    // ── `enum class type`  Definition ───────────────────────────────────────
    enum class type : std::uint8_t {
        // ── Constants ───────────────────────────────────────────────────────
        avl,
        red_black
    };
} // namespace collections::detail::btree

#endif // #ifndef COLLECTIONS_DETAIL_TYPE_HPP
