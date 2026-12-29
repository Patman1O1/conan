#ifndef CONTAINERS_DETAIL_INPLACE_VECTOR_CONCEPTS_HPP
#define CONTAINERS_DETAIL_INPLACE_VECTOR_CONCEPTS_HPP

// ISO C Includes

// ISO C++ Includes
#include <concepts>
#include <ranges>
#include <type_traits>

// Local Includes

namespace containers::detail::inplace_vector {
    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether a vector of `T` can be built from range `R`: the standard's
    // container-compatible-range.
    template<typename R, typename T>
    concept container_compatible_range =
        std::ranges::input_range<R> &&
        std::convertible_to<std::ranges::range_reference_t<R>, T>;

    // Whether a `T` can be value-initialized in a constant expression.
    template<typename T>
    concept constant_default_constructible = requires {
        typename std::bool_constant<(static_cast<void>(T()), true)>;
    };

    // Whether copying a `T` into raw memory, or over another `T`, is the same
    // as copying its bytes. A vector of such a `T` is copied, or assigned,
    // the same way.
    template<typename T>
    concept trivially_copy_assignable =
        std::is_trivially_destructible_v<T> &&
        std::is_trivially_copy_constructible_v<T> &&
        std::is_trivially_copy_assignable_v<T>;

    // Likewise for moving.
    template<typename T>
    concept trivially_move_assignable =
        std::is_trivially_destructible_v<T> &&
        std::is_trivially_move_constructible_v<T> &&
        std::is_trivially_move_assignable_v<T>;
} // namespace containers::detail::inplace_vector

#endif // #ifndef CONTAINERS_DETAIL_INPLACE_VECTOR_CONCEPTS_HPP
