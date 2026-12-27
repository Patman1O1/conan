#ifndef CONTAINERS_DETAIL_HASH_TABLE_CONCEPTS_HPP
#define CONTAINERS_DETAIL_HASH_TABLE_CONCEPTS_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <concepts>
#include <ranges>

// Local Includes

namespace containers::detail::hash_table {
    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether a table of `T` can be built from range `R`: the standard's
    // container-compatible-range.
    template<typename R, typename T>
    concept container_compatible_range =
        std::ranges::input_range<R> &&
        std::convertible_to<std::ranges::range_reference_t<R>, T>;

    // Whether `Alloc` looks like an allocator. The deduction guides use this
    // to tell an allocator from a hash function or a key comparison.
    template<typename Alloc>
    concept allocator_like = requires(Alloc& alloc, std::size_t n) {
        typename Alloc::value_type;
        alloc.deallocate(alloc.allocate(n), n);
    };

    // Whether `Hash` looks like a hash function to the deduction guides, and
    // not like a number of buckets or an allocator.
    template<typename Hash>
    concept hash_like = !std::integral<Hash> && !allocator_like<Hash>;

    // Whether `Hash` and `Pred` can hash other types and compare keys with
    // them, so that lookups needn't build a key.
    template<typename Hash, typename Pred>
    concept transparent = requires {
        typename Hash::is_transparent;
        typename Pred::is_transparent;
    };

    // Whether `K` can stand in for a key where an iterator would also be
    // accepted. Something that converts to an iterator is taken as one.
    template<typename K, typename Hash, typename Pred, typename Iterator>
    concept transparent_key =
        transparent<Hash, Pred> && !std::convertible_to<K, Iterator>;
} // namespace containers::detail::hash_table

#endif // #ifndef CONTAINERS_DETAIL_HASH_TABLE_CONCEPTS_HPP
