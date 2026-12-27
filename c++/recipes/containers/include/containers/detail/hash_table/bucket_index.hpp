#ifndef CONTAINERS_DETAIL_HASH_TABLE_BUCKET_INDEX_HPP
#define CONTAINERS_DETAIL_HASH_TABLE_BUCKET_INDEX_HPP

// ISO C Includes
#include <cstddef>
#include <cstdint>

// ISO C++ Includes
#include <bit>
#include <limits>

namespace containers::detail::hash_table {
    // ── Constants ───────────────────────────────────────────────────────────
    // The fewest buckets a table can have, other than none.
    inline constexpr std::size_t min_bucket_count = 2;

    // ── Functions ───────────────────────────────────────────────────────────
    // The bucket for `hash` among `bucket_count`, which must be a power of
    // two and at least `min_bucket_count`.
    //
    // `std::hash` often returns an integer as it is, so taking its low bits
    // would put, say, multiples of 1024 in very few buckets. Multiplying by
    // 2^64 divided by the golden ratio spreads every bit of the hash into the
    // high bits, which are used instead.
    [[nodiscard]]
    constexpr auto bucket_index(
        const std::size_t hash,
        const std::size_t bucket_count
    ) noexcept -> std::size_t {
        constexpr std::uint64_t multiplier = 0x9E37'79B9'7F4A'7C15;
        constexpr int digits = std::numeric_limits<std::uint64_t>::digits;

        return static_cast<std::size_t>(
            (static_cast<std::uint64_t>(hash) * multiplier) >>
            (digits - std::countr_zero(bucket_count))
        );
    }
} // namespace containers::detail::hash_table

#endif // #ifndef CONTAINERS_DETAIL_HASH_TABLE_BUCKET_INDEX_HPP
