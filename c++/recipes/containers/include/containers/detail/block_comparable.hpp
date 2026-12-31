#ifndef CONTAINERS_DETAIL_BLOCK_COMPARABLE_HPP
#define CONTAINERS_DETAIL_BLOCK_COMPARABLE_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <concepts>
#include <type_traits>

namespace containers::detail {
    // ── Constants ───────────────────────────────────────────────────────────
    // How many elements of type `T` fill a block of 64 bytes.
    template<typename T>
    inline constexpr std::size_t block_size = 64 / sizeof(T);

    // Whether to order integers in blocks. On ARM, GCC vectorizes the plain
    // loop itself, and blocks are slower when the arrays differ early.
#if defined(__aarch64__) && defined(__GNUC__) && !defined(__clang__)
    inline constexpr bool use_blocks = false;
#else
    inline constexpr bool use_blocks = true;
#endif

    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether the standard library orders arrays of `T` with `memcmp`. It does
    // so for unsigned bytes, but not for `bool`.
    template<typename T>
    concept byte_comparable = std::same_as<std::remove_cv_t<T>, std::byte> || (
        std::unsigned_integral<T>
        && sizeof(T) == 1
        && !std::same_as<std::remove_cv_t<T>, bool>
    );

    // Whether to order arrays of `T` by skipping equal blocks first.
    template<typename T>
    concept block_comparable = use_blocks
        && std::integral<T>
        && !byte_comparable<T>;
} // namespace containers::detail

#endif // CONTAINERS_DETAIL_BLOCK_COMPARABLE_HPP
