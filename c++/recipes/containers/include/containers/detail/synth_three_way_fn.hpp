#ifndef CONTAINERS_DETAIL_SYNTH_THREE_WAY_FN_HPP
#define CONTAINERS_DETAIL_SYNTH_THREE_WAY_FN_HPP

// ISO C++ Includes
#include <compare>
#include <concepts>
#include <utility>

namespace containers::detail {
    // ── `struct synth_three_way_fn` Definition ──────────────────────────────
    // Orders two values with `<=>` when they have it, and otherwise with `<`,
    // which gives a weak ordering. This is how `std::array` compares its
    // elements.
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

    // ── Type Aliases ────────────────────────────────────────────────────────
    // The ordering that comparing two values of type `T` gives.
    template<typename T>
    using synth_three_way_result = decltype(
        synth_three_way(std::declval<const T&>(), std::declval<const T&>())
    );
} // namespace containers::detail

#endif // #ifndef CONTAINERS_DETAIL_SYNTH_THREE_WAY_FN_HPP
