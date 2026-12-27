#ifndef CONTAINERS_DETAIL_STACK_CONCEPTS_HPP
#define CONTAINERS_DETAIL_STACK_CONCEPTS_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <concepts>
#include <ranges>

// Local Includes

namespace containers::detail::stack {
    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether a stack of `T` can be built from range `R`: the standard's
    // container-compatible-range.
    template<typename R, typename T>
    concept container_compatible_range =
        std::ranges::input_range<R> &&
        std::convertible_to<std::ranges::range_reference_t<R>, T>;

    // Whether `Alloc` looks like an allocator. The deduction guides use this
    // to tell an allocator from a container.
    template<typename Alloc>
    concept allocator_like = requires(Alloc& alloc, std::size_t n) {
        typename Alloc::value_type;
        alloc.deallocate(alloc.allocate(n), n);
    };
} // namespace containers::detail::stack

#endif // #ifndef CONTAINERS_DETAIL_STACK_CONCEPTS_HPP
