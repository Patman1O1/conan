#ifndef CONTAINERS_ARRAY_HPP
#define CONTAINERS_ARRAY_HPP

// ISO C Includes
#include <cassert>
#include <cstddef>
#include <cstring>

// ISO C++ Includes
#include <algorithm>
#include <compare>
#include <concepts>
#include <functional>
#include <iterator>
#include <optional>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>

// Local Includes
#include "containers/detail/inner_array.hpp"
#include "containers/detail/is_memcmp_ordered.hpp"
#include "containers/detail/synth_three_way_fn.hpp"

namespace containers {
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
        [[no_unique_address]]
        detail::inner_array<value_type, N>::type values;

        // ── Operators ───────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto operator[](const size_type pos) noexcept -> reference {
            assert(pos < N && "containers::array::operator[]: out of range");
            return this->data()[pos];
        }

        [[nodiscard]]
        constexpr auto operator[](
            const size_type pos
        ) const noexcept -> const_reference {
            assert(pos < N && "containers::array::operator[]: out of range");
            return this->data()[pos];
        }

        // ── Static Methods ──────────────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto empty() noexcept -> bool { return N == 0; }

        [[nodiscard]]
        static constexpr auto size() noexcept -> size_type { return N; }

        [[nodiscard]]
        static constexpr auto max_size() noexcept -> size_type { return N; }

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto unchecked_at(
            const size_type pos
        ) noexcept -> reference { return this->operator[](pos); }

        [[nodiscard]]
        constexpr auto unchecked_at(
            const size_type pos
        ) const noexcept -> const_reference { return this->operator[](pos); }

        [[nodiscard]]
        constexpr auto try_at(
            const size_type pos
        ) noexcept -> std::optional<std::reference_wrapper<value_type>> {
            if (pos >= N) [[unlikely]] {
                return std::nullopt;
            }
            return this->unchecked_at(pos);
        }

        [[nodiscard]]
        constexpr auto try_at(
            const size_type pos
        ) const noexcept -> std::optional<std::reference_wrapper<const value_type>> {
            if (pos >= N) [[unlikely]] {
                return std::nullopt;
            }
            return this->unchecked_at(pos);
        }

        [[nodiscard]]
        constexpr auto at(const size_type pos) -> reference {
            if (pos >= N) [[unlikely]] {
                throw std::out_of_range("containers::array::at");
            }
            return this->unchecked_at(pos);
        }

        [[nodiscard]]
        constexpr auto at(const size_type pos) const -> const_reference {
            if (pos >= N) [[unlikely]] {
                throw std::out_of_range("containers::array::at");
            }
            return this->unchecked_at(pos);
        }

        [[nodiscard]]
        constexpr auto unchecked_front() noexcept -> reference {
            assert(
                !empty()
                &&
                "containers::array::unchecked_front: empty array"
            );
            return this->data()[0];
        }

        [[nodiscard]]
        constexpr auto unchecked_front() const noexcept -> const_reference {
            assert(
                !empty()
                &&
                "containers::array::unchecked_front: empty array"
            );
            return this->data()[0];
        }

        [[nodiscard]]
        constexpr auto front() -> reference {
            if (empty()) [[unlikely]] {
                throw std::out_of_range(
                    "containers::array::front: empty array"
                );
            }
            return this->unchecked_front();
        }

        [[nodiscard]]
        constexpr auto front() const -> const_reference {
            if (empty()) [[unlikely]] {
                throw std::out_of_range(
                    "containers::array::front: empty array"
                );
            }
            return this->unchecked_front();
        }

        [[nodiscard]]
        constexpr auto try_front(
        ) noexcept -> std::optional<std::reference_wrapper<value_type>> {
            if (empty()) [[unlikely]] {
                return std::nullopt;
            }
            return this->unchecked_front();
        }

        [[nodiscard]]
        constexpr auto try_front(
        ) const noexcept -> std::optional<
            std::reference_wrapper<const value_type>
        > {
            if (empty()) [[unlikely]] {
                return std::nullopt;
            }

            return this->unchecked_front();
        }

        [[nodiscard]]
        constexpr auto unchecked_back() noexcept -> reference {
            assert(
                !empty()
                &&
                "containers::array::unchecked_back: empty array"
            );
            return this->data()[N - 1];
        }

        [[nodiscard]]
        constexpr auto unchecked_back() const noexcept -> const_reference {
            assert(
                !empty()
                &&
                "containers::array::unchecked_back: empty array"
            );
            return this->data()[N - 1];
        }

        [[nodiscard]]
        constexpr auto back() -> reference {
            if (empty()) [[unlikely]] {
                throw std::out_of_range(
                    "containers::array::back: empty array"
                );
            }
            return this->unchecked_back();
        }

        [[nodiscard]]
        constexpr auto back() const -> const_reference {
            if (empty()) [[unlikely]] {
                throw std::out_of_range(
                    "containers::array::back: empty array"
                );
            }
            return this->unchecked_back();
        }

        [[nodiscard]]
        constexpr auto try_back(
        ) noexcept -> std::optional<std::reference_wrapper<value_type>> {
            if (empty()) [[unlikely]] {
                return std::nullopt;
            }
            return this->unchecked_back();
        }

        [[nodiscard]]
        constexpr auto try_back(
        ) const noexcept -> std::optional<
            std::reference_wrapper<const value_type>
        > {
            if (empty()) [[unlikely]] {
                return std::nullopt;
            }
            return this->unchecked_back();
        }

        [[nodiscard]]
        constexpr auto data() noexcept -> pointer {
            if constexpr (N == 0) {
                return nullptr;
            } else {
                return this->values;
            }
        }

        [[nodiscard]]
        constexpr auto data() const noexcept -> const_pointer {
            if constexpr (N == 0) {
                return nullptr;
            } else {
                return this->values;
            }
        }

        // Views the elements as a span that keeps the size in its type, which
        // `std::span(arr)` only does for a `std::array`.
        [[nodiscard]]
        constexpr auto as_span() noexcept -> std::span<value_type, N> {
            return std::span<value_type, N>(this->data(), N);
        }

        [[nodiscard]]
        constexpr auto as_span(
        ) const noexcept -> std::span<const value_type, N> {
            return std::span<const value_type, N>(this->data(), N);
        }

        [[nodiscard]]
        constexpr auto begin() noexcept -> iterator { return this->data(); }

        [[nodiscard]]
        constexpr auto begin() const noexcept -> const_iterator {
            return this->data();
        }

        [[nodiscard]]
        constexpr auto cbegin() const noexcept -> const_iterator {
            return this->data();
        }

        [[nodiscard]]
        constexpr auto end() noexcept -> iterator { return this->data() + N; }

        [[nodiscard]]
        constexpr auto end() const noexcept -> const_iterator {
            return this->data() + N;
        }

        [[nodiscard]]
        constexpr auto cend() const noexcept -> const_iterator {
            return this->data() + N;
        }

        [[nodiscard]]
        constexpr auto rbegin() noexcept -> reverse_iterator {
            return reverse_iterator(this->end());
        }

        [[nodiscard]]
        constexpr auto rbegin() const noexcept -> const_reverse_iterator {
            return const_reverse_iterator(this->end());
        }

        [[nodiscard]]
        constexpr auto crbegin() const noexcept -> const_reverse_iterator {
            return const_reverse_iterator(this->end());
        }

        [[nodiscard]]
        constexpr auto rend() noexcept -> reverse_iterator {
            return reverse_iterator(this->begin());
        }

        [[nodiscard]]
        constexpr auto rend() const noexcept -> const_reverse_iterator {
            return const_reverse_iterator(this->begin());
        }

        [[nodiscard]]
        constexpr auto crend() const noexcept -> const_reverse_iterator {
            return const_reverse_iterator(this->begin());
        }

        constexpr void fill(const value_type& value) {
            // GCC can't rule out that `value` aliases the array when
            // `value_type` is a struct, so it reloads it for every element. A
            // local copy avoids that, but stops paying off for large structs.
            if constexpr (
                std::is_trivially_copyable_v<value_type>
                && std::copy_constructible<value_type>
                && sizeof(value_type) <= 32
            ) {
                const value_type copy = value;
                std::fill_n(this->data(), N, copy);
            } else {
                std::fill_n(this->data(), N, value);
            }
        }

        constexpr void swap(array& other) noexcept(
            N == 0 || std::is_nothrow_swappable_v<value_type>
        ) requires (N == 0 || std::is_swappable_v<value_type>) {
            std::swap_ranges(this->begin(), this->end(), other.begin());
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    template<typename T, typename... U>
    requires (std::same_as<T, U> && ...)
    array(T, U...) -> array<T, 1 + sizeof...(U)>;

    // ── Operators ───────────────────────────────────────────────────────────
    template<typename T, std::size_t N>
    requires std::equality_comparable<T>
    [[nodiscard]]
    constexpr auto operator==(
        const array<T, N>& lhs,
        const array<T, N>& rhs
    ) -> bool {
        return std::equal(lhs.begin(), lhs.end(), rhs.begin());
    }

    // Compares element by element. Elements are ordered with `<=>` when they
    // have it, and otherwise with `<`, so the result is the ordering `<=>`
    // gives, or `std::weak_ordering`.
    template<typename T, std::size_t N>
    requires requires(const T& value) {
        { value < value } -> std::convertible_to<bool>;
    }
    [[nodiscard]]
    constexpr auto operator<=>(
        const array<T, N>& lhs,
        const array<T, N>& rhs
    ) -> decltype(detail::synth_three_way(
        std::declval<const T&>(), std::declval<const T&>()
    )) {
        if constexpr (N > 0) {
            if constexpr (detail::is_memcmp_ordered_v<T>) {
                if (!std::is_constant_evaluated()) {
                    return std::memcmp(
                        lhs.data(), rhs.data(), N * sizeof(T)
                    ) <=> 0;
                }
            }
            for (std::size_t i = 0; i < N; ++i) {
                auto order = detail::synth_three_way(
                    lhs.values[i], rhs.values[i]
                );
                if (order != 0) {
                    return order;
                }
            }
        }
        return std::strong_ordering::equal;
    }

    // ── Functions ───────────────────────────────────────────────────────────
    template<typename T, std::size_t N>
    requires (N == 0 || std::is_swappable_v<T>)
    constexpr void swap(
        array<T, N>& lhs,
        array<T, N>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) { lhs.swap(rhs); }

    template<std::size_t I, typename T, std::size_t N>
    [[nodiscard]]
    constexpr auto get(array<T, N>& arr) noexcept -> T& {
        static_assert(I < N, "containers::get: index out of range");
        return arr[I];
    }

    template<std::size_t I, typename T, std::size_t N>
    [[nodiscard]]
    constexpr auto get(const array<T, N>& arr) noexcept -> const T& {
        static_assert(I < N, "containers::get: index out of range");
        return arr[I];
    }

    template<std::size_t I, typename T, std::size_t N>
    [[nodiscard]]
    constexpr auto get(array<T, N>&& arr) noexcept -> T&& {
        static_assert(I < N, "containers::get: index out of range");
        return std::move(arr[I]);
    }

    template<std::size_t I, typename T, std::size_t N>
    [[nodiscard]]
    constexpr auto get(const array<T, N>&& arr) noexcept -> const T&& {
        static_assert(I < N, "containers::get: index out of range");
        return std::move(arr[I]);
    }

    // Copies a C array into an `array`.
    template<typename T, std::size_t N>
    requires (!std::is_array_v<T> && std::constructible_from<T, T&>)
    [[nodiscard]]
    constexpr auto to_array(T (&arr)[N]) -> array<std::remove_cv_t<T>, N> {
        return [&]<std::size_t... I>(std::index_sequence<I...>) {
            return array<std::remove_cv_t<T>, N>{arr[I]...};
        }(std::make_index_sequence<N>());
    }

    // Moves a C array's elements into an `array`.
    template<typename T, std::size_t N>
    requires (!std::is_array_v<T> && std::move_constructible<T>)
    [[nodiscard]]
    constexpr auto to_array(T (&&arr)[N]) -> array<std::remove_cv_t<T>, N> {
        return [&]<std::size_t... I>(std::index_sequence<I...>) {
            return array<std::remove_cv_t<T>, N>{std::move(arr[I])...};
        }(std::make_index_sequence<N>());
    }
} // namespace containers

// ── Tuple Protocol ──────────────────────────────────────────────────────────
// Lets `auto [a, b, c] = arr;` unpack an array, as it does a `std::array`.
template<typename T, std::size_t N>
struct std::tuple_size<containers::array<T, N>>
    : std::integral_constant<std::size_t, N> {};

template<std::size_t I, typename T, std::size_t N>
struct std::tuple_element<I, containers::array<T, N>> {
    static_assert(I < N, "std::tuple_element: index out of range");

    using type = T;
};

#endif // CONTAINERS_ARRAY_HPP
