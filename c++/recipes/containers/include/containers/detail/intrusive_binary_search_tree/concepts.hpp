#ifndef CONTAINERS_DETAIL_INTRUSIVE_BINARY_SEARCH_TREE_CONCEPTS_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_BINARY_SEARCH_TREE_CONCEPTS_HPP

// ISO C++ Includes
#include <concepts>
#include <iterator>
#include <ranges>

namespace containers::detail::intrusive_binary_search_tree {
    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether `It` gives objects of type `T` that a tree can link, rather than
    // const objects or temporary ones.
    template<typename It, typename T>
    concept element_iterator =
        std::input_iterator<It> &&
        std::convertible_to<std::iter_reference_t<It>, T&>;

    // Whether `R` is a range of objects of type `T` that a tree can link.
    template<typename R, typename T>
    concept element_range =
        std::ranges::input_range<R> &&
        element_iterator<std::ranges::iterator_t<R>, T>;

    // Whether `Disposer` can be given an element taken out of a tree.
    template<typename Disposer, typename T>
    concept disposer_for = std::invocable<Disposer&, T*>;

    // Whether `Compare` can compare keys with other types, so that lookups
    // needn't build a key.
    template<typename Compare>
    concept transparent = requires { typename Compare::is_transparent; };

    // Whether `K` can stand in for a key where an iterator would also be
    // accepted. Something that converts to an iterator is taken as one.
    template<typename K, typename Compare, typename Iterator>
    concept transparent_key =
        transparent<Compare> && !std::convertible_to<K, Iterator>;
} // namespace containers::detail::intrusive_binary_search_tree

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_BINARY_SEARCH_TREE_CONCEPTS_HPP
