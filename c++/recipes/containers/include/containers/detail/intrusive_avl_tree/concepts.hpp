#ifndef CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_CONCEPTS_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_CONCEPTS_HPP

// ISO C++ Includes
#include <concepts>
#include <iterator>
#include <ranges>
#include <type_traits>

namespace containers::detail::intrusive_avl_tree {
    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether `It` refers to objects that a tree of `T` can link. They must be
    // lvalues, because the tree links the objects themselves.
    template<typename It, typename T>
    concept element_iterator =
        std::input_iterator<It> &&
        std::is_lvalue_reference_v<std::iter_reference_t<It>> &&
        std::convertible_to<std::iter_reference_t<It>, T&>;

    // Whether the objects in range `R` can be linked into a tree of `T`.
    template<typename R, typename T>
    concept element_range =
        std::ranges::input_range<R> &&
        element_iterator<std::ranges::iterator_t<R>, T>;

    // Whether `Compare` can compare elements with other types, so that lookups
    // needn't build an element.
    template<typename Compare>
    concept transparent = requires { typename Compare::is_transparent; };

    // Whether `K` can stand in for an element where an iterator would also be
    // accepted. Something that converts to an iterator is taken as one.
    template<typename K, typename Compare, typename Iterator>
    concept transparent_key =
        transparent<Compare> && !std::convertible_to<K, Iterator>;
} // namespace containers::detail::intrusive_avl_tree

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_CONCEPTS_HPP
