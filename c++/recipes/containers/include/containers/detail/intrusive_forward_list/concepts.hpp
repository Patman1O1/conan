#ifndef CONTAINERS_DETAIL_INTRUSIVE_FORWARD_LIST_CONCEPTS_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_FORWARD_LIST_CONCEPTS_HPP

// ISO C++ Includes
#include <concepts>
#include <iterator>
#include <ranges>
#include <type_traits>

// Local Includes

namespace containers::detail::intrusive_forward_list {
    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether `It` gives access to existing objects of type `T`, which can
    // then be linked. Iterators that make new values, or are const, don't.
    template<typename It, typename T>
    concept element_iterator =
        std::input_iterator<It> &&
        std::convertible_to<std::iter_reference_t<It>, T&>;

    // Whether the elements of range `R` can be linked. A temporary container
    // is refused, because its elements would be destroyed while linked.
    template<typename R, typename T>
    concept element_range =
        std::ranges::input_range<R> &&
        std::convertible_to<std::ranges::range_reference_t<R>, T&> &&
        (
            std::ranges::borrowed_range<R> ||
            std::ranges::view<std::remove_cvref_t<R>>
        );
} // namespace containers::detail::intrusive_forward_list

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_FORWARD_LIST_CONCEPTS_HPP
