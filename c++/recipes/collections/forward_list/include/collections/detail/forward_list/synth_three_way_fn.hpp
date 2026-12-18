#ifndef COLLECTIONS_DETAIL_FORWARD_LIST_SYNTH_THREE_WAY_FN_HPP
#define COLLECTIONS_DETAIL_FORWARD_LIST_SYNTH_THREE_WAY_FN_HPP

namespace collections::detail::forward_list {
    // ── `struct synth_three_way_fn` Definition ──────────────────────────────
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
} // namespace collections::detail::forward_list

#endif // #ifndef COLLECTIONS_DETAIL_FORWARD_LIST_SYNTH_THREE_WAY_FN_HPP
