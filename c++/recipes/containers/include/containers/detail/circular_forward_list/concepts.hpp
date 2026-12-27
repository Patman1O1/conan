#ifndef CONTAINERS_DETAIL_CIRCULAR_FORWARD_LIST_CONCEPTS_HPP
#define CONTAINERS_DETAIL_CIRCULAR_FORWARD_LIST_CONCEPTS_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <concepts>
#include <ranges>

// Local Includes

namespace containers::detail::circular_forward_list {
    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether a circular_forward_list of `T` can be built from range `R`: the
    // standard's container-compatible-range.
    template<typename R, typename T>
    concept container_compatible_range =
        std::ranges::input_range<R> &&
        std::convertible_to<std::ranges::range_reference_t<R>, T>;

    // Whether `Alloc` looks like an allocator. The deduction guides use this
    // to tell an allocator from other arguments.
    template<typename Alloc>
    concept allocator_like = requires(Alloc& alloc, std::size_t n) {
        typename Alloc::value_type;
        alloc.deallocate(alloc.allocate(n), n);
    };
} // namespace containers::detail::circular_forward_list

#endif // #ifndef CONTAINERS_DETAIL_CIRCULAR_FORWARD_LIST_CONCEPTS_HPP
