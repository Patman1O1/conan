#ifndef CONTAINERS_DETAIL_DEQUE_BLOCK_SIZE_HPP
#define CONTAINERS_DETAIL_DEQUE_BLOCK_SIZE_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <bit>

// Local Includes

namespace containers::detail::deque {
    // ── Constants ───────────────────────────────────────────────────────────
    // The number of elements in each block of a `deque<T>`: as many as fit in
    // 512 bytes, but at least 16. Always a power of two, so that finding an
    // element's block takes a shift and a mask instead of a division.
    template<typename T>
    inline constexpr std::size_t block_size = std::max<std::size_t>(
        std::bit_floor(std::size_t{512} / sizeof(T)),
        16
    );
} // namespace containers::detail::deque

#endif // #ifndef CONTAINERS_DETAIL_DEQUE_BLOCK_SIZE_HPP
