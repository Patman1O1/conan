#ifndef COLLECTIONS_DETAIL_CIRCULAR_ARRAY_STORAGE_HPP
#define COLLECTIONS_DETAIL_CIRCULAR_ARRAY_STORAGE_HPP

// ISO C Includes
#include <cstddef>

namespace collections::detail::circular_array {
    // ── `struct storage` Definition ─────────────────────────────────────────
    // Where a `circular_array<T, N>` keeps its elements. A C array can't
    // have zero elements, so an empty array keeps an empty struct instead.
    template<typename T, std::size_t N>
    struct storage {
        // ── Type Aliases ────────────────────────────────────────────────────
        using type = T[N];
    };

    template<typename T>
    struct storage<T, 0> {
        // ── `struct type` Definition ────────────────────────────────────────
        struct type {};
    };
} // namespace collections::detail::circular_array

#endif // #ifndef COLLECTIONS_DETAIL_CIRCULAR_ARRAY_STORAGE_HPP
