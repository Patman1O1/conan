#ifndef CONTAINERS_DETAIL_BLOCK_COMPARABLE_HPP
#define CONTAINERS_DETAIL_BLOCK_COMPARABLE_HPP

// ISO C++ Includes
#include <concepts>
#include <type_traits>

namespace containers::detail {
    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether ordering arrays of `T` is faster when equal blocks are skipped
    // first. That holds for integers, except unsigned bytes, which the standard
    // library already orders with `memcmp`. It doesn't do so for `bool`.
    template<typename T>
    concept block_comparable = std::integral<T> && (
        sizeof(T) > 1
        || std::is_signed_v<T>
        || std::same_as<std::remove_cv_t<T>, bool>
    );
} // namespace containers::detail

#endif // CONTAINERS_DETAIL_BLOCK_COMPARABLE_HPP
