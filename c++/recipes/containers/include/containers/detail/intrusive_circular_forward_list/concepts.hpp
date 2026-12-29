#ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_FORWARD_LIST_CONCEPTS_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_FORWARD_LIST_CONCEPTS_HPP

// ISO C++ Includes
#include <concepts>
#include <iterator>
#include <ranges>

namespace containers::detail::intrusive_circular_forward_list {
    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether iterator `It` gives access to existing objects of type `T`,
    // which can then be linked into a list. Its elements may also be
    // `std::reference_wrapper<T>`.
    template<typename It, typename T>
    concept element_iterator =
        std::input_iterator<It> &&
        std::convertible_to<std::iter_reference_t<It>, T&>;

    // The same for the elements of range `R`.
    template<typename R, typename T>
    concept element_range =
        std::ranges::input_range<R> &&
        std::convertible_to<std::ranges::range_reference_t<R>, T&>;
} // namespace containers::detail::intrusive_circular_forward_list

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_FORWARD_LIST_CONCEPTS_HPP
