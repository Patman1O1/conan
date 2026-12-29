#ifndef CONTAINERS_DETAIL_DEQUE_CONCEPTS_HPP
#define CONTAINERS_DETAIL_DEQUE_CONCEPTS_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <concepts>
#include <iterator>
#include <ranges>

// Local Includes

namespace containers::detail::deque {
    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether a deque of `T` can be built from range `R`: the standard's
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

    // Whether `Alloc` looks like an allocator. The deduction guides use this
    // to tell an allocator from other arguments.
    template<typename Alloc>
    concept allocator_like = requires(Alloc& alloc, std::size_t n) {
        typename Alloc::value_type;
        alloc.deallocate(alloc.allocate(n), n);
    };
} // namespace containers::detail::deque

#endif // #ifndef CONTAINERS_DETAIL_DEQUE_CONCEPTS_HPP
