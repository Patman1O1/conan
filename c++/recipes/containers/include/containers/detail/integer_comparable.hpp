#ifndef CONTAINERS_DETAIL_INTEGER_COMPARABLE_HPP
#define CONTAINERS_DETAIL_INTEGER_COMPARABLE_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <concepts>
#include <type_traits>

namespace containers::detail {
    // ── Constants ───────────────────────────────────────────────────────────
    // The size of the largest integers that are faster to compare in blocks.
    // On ARM, GCC vectorizes the standard library's own loop, which then beats
    // blocks for integers of 4 bytes and up.
#if defined(__aarch64__) && defined(__GNUC__) && !defined(__clang__)
    inline constexpr std::size_t max_block_comparable_size = 2;
#else
    inline constexpr std::size_t max_block_comparable_size = 64;
#endif

    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether `T` is an integer that the standard library doesn't already order
    // with `memcmp`. It does so for unsigned bytes, but not for `bool`.
    template<typename T>
    concept integer_comparable = std::integral<T> && (
        sizeof(T) > 1
        || std::is_signed_v<T>
        || std::same_as<std::remove_cv_t<T>, bool>
    );

    // Whether ordering arrays of `T` is faster when equal blocks are skipped
    // first.
    template<typename T>
    concept block_comparable = integer_comparable<T>
        && sizeof(T) <= max_block_comparable_size;
} // namespace containers::detail

#endif // CONTAINERS_DETAIL_INTEGER_COMPARABLE_HPP
