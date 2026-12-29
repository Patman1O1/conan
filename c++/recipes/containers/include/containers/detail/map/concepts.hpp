#ifndef CONTAINERS_DETAIL_MAP_CONCEPTS_HPP
#define CONTAINERS_DETAIL_MAP_CONCEPTS_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <concepts>
#include <iterator>
#include <ranges>
#include <tuple>
#include <type_traits>
#include <utility>

// Local Includes

namespace containers::detail::map {
    // ── Type Aliases ────────────────────────────────────────────────────────
    // What the deduction guides take from an iterator's or a range's elements,
    // which may be anything like a pair.
    template<typename Pair>
    using pair_key_t = std::remove_const_t<std::tuple_element_t<0, Pair>>;

    template<typename Pair>
    using pair_mapped_t = std::tuple_element_t<1, Pair>;

    template<typename It>
    using iter_key_t = pair_key_t<std::iter_value_t<It>>;

    template<typename It>
    using iter_mapped_t = pair_mapped_t<std::iter_value_t<It>>;

    template<typename It>
    using iter_element_t = std::pair<const iter_key_t<It>, iter_mapped_t<It>>;

    template<typename R>
    using range_key_t = iter_key_t<std::ranges::iterator_t<R>>;

    template<typename R>
    using range_mapped_t = iter_mapped_t<std::ranges::iterator_t<R>>;

    template<typename R>
    using range_element_t = iter_element_t<std::ranges::iterator_t<R>>;

    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether a map with elements of type `T` can be built from range `R`: the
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
    template<typename K, typename Compare, typename Iterator, typename ConstIt>
    concept transparent_key =
        transparent<Compare> &&
        !std::is_convertible_v<K, Iterator> &&
        !std::is_convertible_v<K, ConstIt>;

    // ── Constants ───────────────────────────────────────────────────────────
    // Whether `Args` are what an element is made from, and they already hold
    // its key: a pair with a `Key`, or a `Key` and something else. An element
    // whose key is a duplicate then needn't be made at all.
    template<typename Key, typename... Args>
    inline constexpr bool holds_key = false;

    template<typename Key, typename First, typename Second>
    inline constexpr bool holds_key<Key, std::pair<First, Second>> =
        std::is_same_v<std::remove_cvref_t<First>, Key>;

    template<typename Key, typename First, typename Second>
    inline constexpr bool holds_key<Key, First, Second> =
        std::is_same_v<First, Key>;
} // namespace containers::detail::map

#endif // #ifndef CONTAINERS_DETAIL_MAP_CONCEPTS_HPP
