#ifndef CONTAINERS_DETAIL_CIRCULAR_VECTOR_CONCEPTS_HPP
#define CONTAINERS_DETAIL_CIRCULAR_VECTOR_CONCEPTS_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <concepts>
#include <iterator>
#include <ranges>

// Local Includes

namespace containers::detail::circular_vector {
    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether a vector of `T` can be built from range `R`: the standard's
    // container-compatible-range.
    template<typename R, typename T>
    concept container_compatible_range =
        std::ranges::input_range<R> &&
        std::convertible_to<std::ranges::range_reference_t<R>, T>;

    // Whether the elements between an `It` and a `Sent` can be counted before
    // any of them is read.
    template<typename It, typename Sent>
    concept countable =
        std::forward_iterator<It> || std::sized_sentinel_for<Sent, It>;

    // Likewise for the elements of range `R`.
    template<typename R>
    concept countable_range =
        std::ranges::forward_range<R> || std::ranges::sized_range<R>;

    // Whether `Alloc` looks like an allocator. The deduction guides use this
    // to tell an allocator from other arguments.
    template<typename Alloc>
    concept allocator_like = requires(Alloc& alloc, std::size_t n) {
        typename Alloc::value_type;
        alloc.deallocate(alloc.allocate(n), n);
    };
} // namespace containers::detail::circular_vector

#endif // #ifndef CONTAINERS_DETAIL_CIRCULAR_VECTOR_CONCEPTS_HPP
