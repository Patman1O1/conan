#ifndef COLLECTIONS_DETAIL_CIRCULAR_ARRAY_SYNTH_THREE_WAY_FN_HPP
#define COLLECTIONS_DETAIL_CIRCULAR_ARRAY_SYNTH_THREE_WAY_FN_HPP

// ISO C Includes

// ISO C++ Includes
#include <compare>
#include <concepts>

// Local Includes

namespace collections::detail::circular_array {
    // ── `struct synth_three_way_fn` Definition ──────────────────────────────
    // Orders two values with `<=>` when they have it, and otherwise with `<`,
    // which gives a weak ordering. `circular_array` compares its elements
    // this way, as `std::array` does.
    struct synth_three_way_fn {
        // ── Operators ───────────────────────────────────────────────────────
        template<typename T, typename U>
        [[nodiscard]]
        constexpr auto operator()(
            const T& lhs,
            const U& rhs
        ) const requires requires {
            { lhs < rhs } -> std::convertible_to<bool>;
            { rhs < lhs } -> std::convertible_to<bool>;
        } {
            if constexpr (std::three_way_comparable_with<T, U>) {
                return lhs <=> rhs;
            } else {
                if (lhs < rhs) {
                    return std::weak_ordering::less;
                }

                if (rhs < lhs) {
                    return std::weak_ordering::greater;
                }

                return std::weak_ordering::equivalent;
            }
        }
    };

    // ── Constants ───────────────────────────────────────────────────────────
    inline constexpr synth_three_way_fn synth_three_way{};
} // namespace collections::detail::circular_array

#endif // #ifndef COLLECTIONS_DETAIL_CIRCULAR_ARRAY_SYNTH_THREE_WAY_FN_HPP
