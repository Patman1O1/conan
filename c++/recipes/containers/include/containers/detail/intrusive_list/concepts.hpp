#ifndef CONTAINERS_DETAIL_INTRUSIVE_LIST_CONCEPTS_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_LIST_CONCEPTS_HPP

// ISO C++ Includes
#include <concepts>
#include <iterator>
#include <ranges>

namespace containers::detail::intrusive_list {
    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether `It` refers to existing objects that a list of `T` can link. It
    // may do so through a `std::reference_wrapper`.
    template<typename It, typename T>
    concept element_iterator =
        std::input_iterator<It> &&
        std::convertible_to<std::iter_reference_t<It>, T&>;

    // The same for the elements of range `R`.
    template<typename R, typename T>
    concept element_range =
        std::ranges::input_range<R> &&
        std::convertible_to<std::ranges::range_reference_t<R>, T&>;
} // namespace containers::detail::intrusive_list

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_LIST_CONCEPTS_HPP
