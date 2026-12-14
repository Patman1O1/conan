#ifndef COLLECTIONS_DETAIL_BTREE_SYNTH_THREE_WAY_FN_HPP
#define COLLECTIONS_DETAIL_BTREE_SYNTH_THREE_WAY_FN_HPP

// ISO C Includes

// ISO C++ Includes
#include <compare>
#include <concepts>
#include <utility>

// Local Includes

namespace collections::detail::btree {
    // ── `struct synth_three_way_fn` Definition ──────────────────────────────
    // Orders two values with `<=>` when they have it, and otherwise with `<`,
    // which gives a weak ordering. This is how `std::set` orders its elements
    // when comparing two sets.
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

    // ── Type Aliases ────────────────────────────────────────────────────────
    // The ordering `synth_three_way_fn` gives for two values of type `T`.
    template<typename T>
    using synth_three_way_result = decltype(
        synth_three_way_fn()(std::declval<T&>(), std::declval<T&>())
    );
} // namespace collections::detail::btree

#endif // #ifndef COLLECTIONS_DETAIL_BTREE_SYNTH_THREE_WAY_FN_HPP
