#ifndef COLLECTIONS_DETAIL_INNER_ARRAY_HPP
#define COLLECTIONS_DETAIL_INNER_ARRAY_HPP

// ISO C Includes
#include <cstddef>

namespace collections::detail {
    // ── `struct inner_array` Definition ─────────────────────────────────────
    template<typename T, std::size_t N>
    struct inner_array {
        // ── Type Aliases ────────────────────────────────────────────────────
        using type = T[N];
    };

    template<typename T>
    struct inner_array<T, 0> {
        // ── `struct type` Definition ────────────────────────────────────────
        struct type {};
    };
} // namespace collections::detail

#endif // #ifndef COLLECTIONS_DETAIL_INNER_ARRAY_HPP
