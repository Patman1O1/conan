#ifndef COLLECTIONS_ARRAY_HPP
#define COLLECTIONS_ARRAY_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <compare>
#include <concepts>
#include <iterator>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace collections::detail::array {
    // ── `struct storage` Definition ─────────────────────────────────────────
    // Where an `array<T, N>` keeps its elements. A C array can't have zero
    // elements, so an empty array keeps an empty struct instead.
    template<typename T, std::size_t N>
    struct storage {
        // ── Type Aliases ────────────────────────────────────────────────────
        using type = T[N];
    };

    template<typename T>
    struct storage<T, 0> {
        // ── `struct type` Definition ────────────────────────────────────────
        struct type {};
    };

    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether `T[]{args...}` is valid: each argument copy-initializes a `T`
    // without narrowing, exactly as aggregate initialization would.
    template<typename T, typename... Args>
    concept list_initializable = requires(Args&&... args) {
        std::type_identity_t<T[]>{std::forward<Args>(args)...};
    };

    // Whether `T[]{{}}` is valid: a `T` can be copy-initialized from `{}`,
    // which is how aggregate initialization fills elements left without a
    // value. Unlike `std::default_initializable`, this rules out a type
    // whose default constructor is `explicit`.
    template<typename T>
    concept list_value_initializable = requires {
        std::type_identity_t<T[]>{{}};
    };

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
} // namespace collections::detail::array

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
        // A `value_type[N]`, or an empty struct when `N` is 0.
        [[no_unique_address]]
        detail::array::storage<value_type, N>::type values;

        // ── Constructors ────────────────────────────────────────────────────
        // Leaves trivial elements uninitialized, as `std::array` does.
        // `array<T, N>{}` value-initializes them instead.
        constexpr array() noexcept(
            std::is_nothrow_default_constructible_v<value_type>
        ) = default;

        // Initializes the first elements from `args`, in order, and
        // value-initializes the rest, as `std::array`'s aggregate
        // initialization does. Passing more than `N` values, or values that
        // would narrow, doesn't compile.
        template<typename... Args>
        requires (
            sizeof...(Args) >= 1 &&
            sizeof...(Args) <= N &&
            !(
                sizeof...(Args) == 1 &&
                (std::same_as<std::remove_cvref_t<Args>, array> && ...)
            ) &&
            detail::array::list_initializable<value_type, Args...> &&
            (
                sizeof...(Args) == N ||
                detail::array::list_value_initializable<value_type>
            )
        )
        constexpr array(Args&&... args) noexcept(
            (std::is_nothrow_constructible_v<value_type, Args> && ...) &&
            (
                sizeof...(Args) == N ||
                std::is_nothrow_default_constructible_v<value_type>
            )
        ) : values{std::forward<Args>(args)...} {}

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
        constexpr auto operator=(const array&) noexcept(
            std::is_nothrow_copy_assignable_v<value_type>
        ) -> array& = default;

        constexpr auto operator=(array&&) noexcept(
            std::is_nothrow_move_assignable_v<value_type>
        ) -> array& = default;

        // Only an index less than `N` may be used.
        [[nodiscard]]
        constexpr auto operator[](const size_type pos) noexcept -> reference {
            return this->data()[pos];
        }

        [[nodiscard]]
        constexpr auto operator[](
            const size_type pos
        ) const noexcept -> const_reference {
            return this->data()[pos];
        }

        // ── Friend Functions ────────────────────────────────────────────────
        [[nodiscard]]
        friend constexpr auto operator==(
            const array& lhs,
            const array& rhs
        ) -> bool requires std::equality_comparable<value_type> {
            return std::equal(lhs.begin(), lhs.end(), rhs.begin());
        }

        // Compares element by element. Elements are ordered with `<=>` when
        // they have it, and otherwise with `<`.
        [[nodiscard]]
        friend constexpr auto operator<=>(
            const array& lhs,
            const array& rhs
        ) requires requires(const value_type& value) {
            { value < value } -> std::convertible_to<bool>;
        } {
            return std::lexicographical_compare_three_way(
                lhs.begin(),
                lhs.end(),
                rhs.begin(),
                rhs.end(),
                detail::array::synth_three_way
            );
        }

        friend constexpr void swap(array& lhs, array& rhs) noexcept(
            N == 0 || std::is_nothrow_swappable_v<value_type>
        ) requires (N == 0 || std::is_swappable_v<value_type>) {
            lhs.swap(rhs);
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
        constexpr auto at(const size_type pos) -> reference {
            if (pos >= N) [[unlikely]] {
                throw std::out_of_range("collections::array::at");
            }
            return this->data()[pos];
        }

        [[nodiscard]]
        constexpr auto at(const size_type pos) const -> const_reference {
            if (pos >= N) [[unlikely]] {
                throw std::out_of_range("collections::array::at");
            }
            return this->data()[pos];
        }

        // Only a non-empty array has a first element.
        [[nodiscard]]
        constexpr auto front() noexcept -> reference {
            return this->data()[0];
        }

        [[nodiscard]]
        constexpr auto front() const noexcept -> const_reference {
            return this->data()[0];
        }

        // Only a non-empty array has a last element.
        [[nodiscard]]
        constexpr auto back() noexcept -> reference {
            return this->data()[N - 1];
        }

        [[nodiscard]]
        constexpr auto back() const noexcept -> const_reference {
            return this->data()[N - 1];
        }

        // Null when the array is empty.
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
            std::fill_n(this->data(), N, value);
        }

        constexpr void swap(array& other) noexcept(
            N == 0 || std::is_nothrow_swappable_v<value_type>
        ) requires (N == 0 || std::is_swappable_v<value_type>) {
            std::swap_ranges(this->begin(), this->end(), other.begin());
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    // `array{1, 2, 3}` is an `array<int, 3>`. Every value must have the same
    // type, as with `std::array`.
    template<typename T, typename... U>
    requires (std::same_as<T, U> && ...)
    array(T, U...) -> array<T, 1 + sizeof...(U)>;

    // ── Functions ───────────────────────────────────────────────────────────
    template<std::size_t I, typename T, std::size_t N>
    [[nodiscard]]
    constexpr auto get(array<T, N>& arr) noexcept -> T& {
        static_assert(I < N, "collections::get: index out of range");
        return arr[I];
    }

    template<std::size_t I, typename T, std::size_t N>
    [[nodiscard]]
    constexpr auto get(const array<T, N>& arr) noexcept -> const T& {
        static_assert(I < N, "collections::get: index out of range");
        return arr[I];
    }

    template<std::size_t I, typename T, std::size_t N>
    [[nodiscard]]
    constexpr auto get(array<T, N>&& arr) noexcept -> T&& {
        static_assert(I < N, "collections::get: index out of range");
        return std::move(arr[I]);
    }

    template<std::size_t I, typename T, std::size_t N>
    [[nodiscard]]
    constexpr auto get(const array<T, N>&& arr) noexcept -> const T&& {
        static_assert(I < N, "collections::get: index out of range");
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
} // namespace collections

// ── Tuple Protocol ──────────────────────────────────────────────────────────
// Lets `auto [a, b, c] = arr;` unpack an array, as it does a `std::array`.
template<typename T, std::size_t N>
struct std::tuple_size<collections::array<T, N>>
    : std::integral_constant<std::size_t, N> {};

template<std::size_t I, typename T, std::size_t N>
struct std::tuple_element<I, collections::array<T, N>> {
    static_assert(I < N, "std::tuple_element: index out of range");

    using type = T;
};

#endif // #ifndef COLLECTIONS_ARRAY_HPP
