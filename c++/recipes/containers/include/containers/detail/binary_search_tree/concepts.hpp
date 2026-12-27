#ifndef CONTAINERS_DETAIL_BINARY_SEARCH_TREE_CONCEPTS_HPP
#define CONTAINERS_DETAIL_BINARY_SEARCH_TREE_CONCEPTS_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <concepts>
#include <ranges>

// Local Includes

namespace containers::detail::binary_search_tree {
    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether a tree of `T` can be built from range `R`: the
    // standard's container-compatible-range.
    template<typename R, typename T>
    concept container_compatible_range =
        std::ranges::input_range<R> &&
        std::convertible_to<std::ranges::range_reference_t<R>, T>;

    // Whether `Alloc` looks like an allocator. The deduction guides use this
    // to tell an allocator from a comparator.
    template<typename Alloc>
    concept allocator_like = requires(Alloc& alloc, std::size_t n) {
        typename Alloc::value_type;
        alloc.deallocate(alloc.allocate(n), n);
    };

    // Whether `Compare` can compare keys with other types, so that lookups
    // needn't build a key.
    template<typename Compare>
    concept transparent = requires { typename Compare::is_transparent; };

    // Whether `K` can stand in for a key where an iterator would also be
    // accepted. Something that converts to an iterator is taken as one.
    template<typename K, typename Compare, typename Iterator>
    concept transparent_key =
        transparent<Compare> && !std::convertible_to<K, Iterator>;
} // namespace containers::detail::binary_search_tree

#endif // #ifndef CONTAINERS_DETAIL_BINARY_SEARCH_TREE_CONCEPTS_HPP
