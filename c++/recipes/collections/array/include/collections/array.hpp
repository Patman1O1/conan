#ifndef COLLECTIONS_ARRAY_HPP
#define COLLECTIONS_ARRAY_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <initializer_list>
#include <iterator>
#include <type_traits>
#include <utility>

namespace collections {
    // ── `class array` Definition ────────────────────────────────────────────
    template<typename T, std::size_t N>
    class array {
    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        using size_type = std::size_t;

        using difference_type = std::ptrdiff_t;

        using pointer = value_type*;

        using const_pointer = const value_type*;

        using reference = value_type&;

        using const_reference = const value_type&;

        using iterator = pointer;

        using const_iterator = const_pointer;

        using reverse_iterator = std::reverse_iterator<iterator>;

        using const_reverse_iterator = std::reverse_iterator<const_iterator>;

        // ── Fields ──────────────────────────────────────────────────────────
        value_type values[N];

        // ── Constructors ────────────────────────────────────────────────────
        constexpr array() noexcept(
            std::is_nothrow_default_constructible_v<value_type>
        ) = default;

        constexpr array(const std::initializer_list<value_type> values) {
            size_type i = 0;
            for (const value_type& value : values) {
                this->values[i] = value;
                ++i;
            }
        }

        constexpr array(const array&) noexcept(
            std::is_nothrow_copy_constructible_v<value_type>
        ) = default;

        constexpr array(array&&) noexcept(
            std::is_nothrow_move_constructible_v<value_type>
        ) = default;

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~array() noexcept(
            std::is_nothrow_destructible_v<value_type>
        ) = default;

        // ── Operators ───────────────────────────────────────────────────────

        // ── Static Methods ──────────────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto size() noexcept -> size_type { return N; }

        // ── Methods ─────────────────────────────────────────────────────────

    };
} // namespace collections

#endif // #ifndef COLLECTIONS_ARRAY_HPP
