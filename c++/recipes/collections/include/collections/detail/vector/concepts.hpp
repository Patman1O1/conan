#ifndef COLLECTIONS_DETAIL_VECTOR_CONCEPTS_HPP
#define COLLECTIONS_DETAIL_VECTOR_CONCEPTS_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <concepts>
#include <ranges>

// Local Includes

namespace collections::detail::vector {
    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether a vector of `T` can be built from range `R`: the standard's
    // container-compatible-range.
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
} // namespace collections::detail::vector

#endif // #ifndef COLLECTIONS_DETAIL_VECTOR_CONCEPTS_HPP
