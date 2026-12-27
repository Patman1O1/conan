#ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_CONCEPTS_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_CONCEPTS_HPP

// ISO C++ Includes
#include <concepts>
#include <iterator>
#include <ranges>
#include <type_traits>

namespace containers::detail::intrusive_circular_list {
    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether `It` gives existing objects of type `T`, rather than values to
    // copy, so that an intrusive_circular_list can link them. This includes
    // iterators over `std::reference_wrapper<T>`.
    template<typename It, typename T>
    concept element_iterator =
        std::input_iterator<It> &&
        std::convertible_to<std::iter_reference_t<It>, T&>;

    // The same for the elements of range `R`.
    template<typename R, typename T>
    concept element_range =
        std::ranges::input_range<R> &&
        std::convertible_to<std::ranges::range_reference_t<R>, T&>;

    // Whether `It` gives references to objects that aren't const. The
    // deduction guides take the element type from such a reference.
    template<typename It>
    concept mutable_lvalue_iterator =
        std::input_iterator<It> &&
        std::is_lvalue_reference_v<std::iter_reference_t<It>> &&
        !std::is_const_v<std::remove_reference_t<std::iter_reference_t<It>>>;
} // namespace containers::detail::intrusive_circular_list

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_CONCEPTS_HPP
