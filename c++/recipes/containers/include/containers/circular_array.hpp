#ifndef CONTAINERS_CIRCULAR_ARRAY_HPP
#define CONTAINERS_CIRCULAR_ARRAY_HPP

// ISO C Includes
#include <cassert>
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <concepts>
#include <functional>
#include <iterator>
#include <optional>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>

// Local Includes
#include "containers/detail/circular_array/concepts.hpp"
#include "containers/detail/circular_array/const_iterator.hpp"
#include "containers/detail/circular_array/iterator.hpp"
#include "containers/detail/inner_array.hpp"
#include "containers/detail/synth_three_way_fn.hpp"

namespace containers {
    // ── `class circular_array` Definition ───────────────────────────────────
    template<typename T, std::size_t N>
    class circular_array {
    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        using size_type = std::size_t;

        using difference_type = std::ptrdiff_t;

        using pointer = value_type*;

        using const_pointer = const value_type*;

        using reference = value_type&;

        using const_reference = const value_type&;

        using iterator = detail::circular_array::iterator<T, N>;

        using const_iterator = detail::circular_array::const_iterator<T, N>;

        using reverse_iterator = std::reverse_iterator<iterator>;

        using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    private:
        // ── Fields ──────────────────────────────────────────────────────────
        // A `value_type[N]`, or an empty struct when `N` is 0.
        [[no_unique_address]]
        detail::inner_array<value_type, N>::type values;

        // The slot holding element 0. Always less than `N`, or 0 when `N` is.
        size_type offset = 0;

        // ── Methods (Private) ───────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto get_values() noexcept -> pointer {
            if constexpr (N == 0) {
                return nullptr;
            } else {
                return this->values;
            }
        }

        [[nodiscard]]
        constexpr auto get_values() const noexcept -> const_pointer {
            if constexpr (N == 0) {
                return nullptr;
            } else {
                return this->values;
            }
        }

        // The slot holding element `pos`, for any `pos`: indexes past the
        // end wrap around.
        [[nodiscard]]
        constexpr auto slot(const size_type pos) const noexcept -> size_type {
            if constexpr (N == 0) {
                return 0;
            } else {
                size_type i = this->offset + (pos % N);
                if (i >= N) {
                    i -= N;
                }
                return i;
            }
        }

    public:
        // ── Constructors ────────────────────────────────────────────────────
        // Value-initializes every element, so an array of `int`s starts as
        // zeros. Unlike `std::array`, a `circular_array` isn't an aggregate,
        // so leaving them uninitialized would make `circular_array<T, N>{}`
        // behave differently on different compilers in constant expressions.
        constexpr circular_array() noexcept(
            std::is_nothrow_default_constructible_v<value_type>
        ) requires (
            N == 0 || std::default_initializable<value_type>
        ) : values(), offset(0) {}

        // Initializes the first elements from `args`, in order, and
        // value-initializes the rest. Passing more than `N` values, or
        // values that would narrow, doesn't compile.
        template<typename... Args>
        requires (
            sizeof...(Args) >= 1 &&
            sizeof...(Args) <= N &&
            !(
                sizeof...(Args) == 1 &&
                (
                    std::same_as<std::remove_cvref_t<Args>, circular_array> &&
                    ...
                )
            ) &&
            detail::circular_array::list_initializable<value_type, Args...> &&
            (
                sizeof...(Args) == N ||
                detail::circular_array::list_value_initializable<value_type>
            )
        )
        constexpr circular_array(Args&&... args) noexcept(
            (std::is_nothrow_constructible_v<value_type, Args> && ...) &&
            (
                sizeof...(Args) == N ||
                std::is_nothrow_default_constructible_v<value_type>
            )
        ) : values{std::forward<Args>(args)...}, offset(0) {}

        // ── Operators ───────────────────────────────────────────────────────
        // Wraps around: `arr[N + i]` is `arr[i]`. `N` must not be 0.
        [[nodiscard]]
        constexpr auto operator[](const size_type pos) noexcept -> reference {
            return this->get_values()[this->slot(pos)];
        }

        [[nodiscard]]
        constexpr auto operator[](
            const size_type pos
        ) const noexcept -> const_reference {
            return this->get_values()[this->slot(pos)];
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
        ) noexcept -> reference {
            assert(
                !this->empty()
                &&
                "containers::circular_array: circular_array is empty"
            );
            return (*this)[pos];
        }

        [[nodiscard]]
        constexpr auto unchecked_at(
            const size_type pos
        ) const noexcept -> const_reference {
            assert(
                !this->empty()
                &&
                "containers::circular_array: circular_array is empty"
            );
            return (*this)[pos];
        }

        [[nodiscard]]
        constexpr auto at(const size_type pos) -> reference {
            if (this->empty()) [[unlikely]] {
                throw std::out_of_range(
                    "containers::circular_array: circular_array is empty"
                );
            }
            return this->unchecked_at(pos);
        }

        [[nodiscard]]
        constexpr auto at(
            const size_type pos
        ) const -> const_reference {
            if (this->empty()) [[unlikely]] {
                throw std::out_of_range(
                    "containers::circular_array: circular_array is empty"
                );
            }
            return this->unchecked_at(pos);
        }

        [[nodiscard]]
        constexpr auto try_at(
            const size_type pos
        ) noexcept -> std::optional<std::reference_wrapper<value_type>> {
            if (this->empty()) [[unlikely]] {
                return std::nullopt;
            }
            return this->unchecked_at(pos);
        }

        [[nodiscard]]
        constexpr auto try_at(
            const size_type pos
        ) const noexcept -> std::optional<
            std::reference_wrapper<const value_type>
        > {
            if (this->empty()) [[unlikely]] {
                return std::nullopt;
            }
            return this->unchecked_at(pos);
        }

        [[nodiscard]]
        constexpr auto unchecked_front() noexcept -> reference {
            return this->unchecked_at(0);
        }

        [[nodiscard]]
        constexpr auto unchecked_front() const noexcept -> const_reference {
            return this->unchecked_at(0);
        }

        // Only a non-empty array has a first element.
        [[nodiscard]]
        constexpr auto front() -> reference {
            return this->at(0);
        }

        [[nodiscard]]
        constexpr auto front() const noexcept -> const_reference {
            return this->at(0);
        }

        [[nodiscard]]
        constexpr auto try_front(
        ) noexcept -> std::optional<std::reference_wrapper<value_type>> {
            return this->try_at(0);
        }

        [[nodiscard]]
        constexpr auto try_front(
        ) const noexcept -> std::optional<
            std::reference_wrapper<const value_type>
        > { return this->try_at(0); }

        [[nodiscard]]
        constexpr auto unchecked_back() noexcept -> reference {
            return this->unchecked_at(N - 1);
        }

        [[nodiscard]]
        constexpr auto unchecked_back() const noexcept -> const_reference {
            return this->unchecked_at(N - 1);
        }

        // Only a non-empty array has a last element.
        [[nodiscard]]
        constexpr auto back() -> reference {
            return this->at(N - 1);
        }

        [[nodiscard]]
        constexpr auto back() const -> const_reference {
            return this->at(N - 1);
        }

        [[nodiscard]]
        constexpr auto try_back(
        ) noexcept -> std::optional<std::reference_wrapper<value_type>> {
            return this->try_at(N - 1);
        }

        [[nodiscard]]
        constexpr auto try_back(
        ) const noexcept -> std::optional<std::reference_wrapper<const value_type>> {
            return this->try_at(N - 1);
        }

        [[nodiscard]]
        constexpr auto begin() noexcept -> iterator {
            return iterator(this->get_values(), this->offset, 0);
        }

        [[nodiscard]]
        constexpr auto begin() const noexcept -> const_iterator {
            return const_iterator(this->get_values(), this->offset, 0);
        }

        [[nodiscard]]
        constexpr auto cbegin() const noexcept -> const_iterator {
            return this->begin();
        }

        [[nodiscard]]
        constexpr auto end() noexcept -> iterator {
            return iterator(this->get_values(), this->offset, N);
        }

        [[nodiscard]]
        constexpr auto end() const noexcept -> const_iterator {
            return const_iterator(this->get_values(), this->offset, N);
        }

        [[nodiscard]]
        constexpr auto cend() const noexcept -> const_iterator {
            return this->end();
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
            return this->rbegin();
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
            return this->rend();
        }

        // Makes element `k` the first, in constant time: `arr[k]` becomes
        // `arr[0]`. Wraps, so rotating by `N` changes nothing.
        constexpr void rotate_left(const size_type k = 1) noexcept {
            if constexpr (N != 0) {
                this->offset = this->slot(k);
            }
        }

        // Moves the first element to position `k`, in constant time: `arr[0]`
        // becomes `arr[k]`. Wraps, so rotating by `N` changes nothing.
        constexpr void rotate_right(const size_type k = 1) noexcept {
            if constexpr (N != 0) {
                this->offset = this->slot(N - k % N);
            }
        }

        // Overwrites the first element, the oldest, with `value`, and makes
        // it the last, in constant time. The array stays full, so this keeps
        // the latest `N` values pushed. `N` must not be 0.
        constexpr void push_back(const value_type& value) {
            this->front() = value;
            this->rotate_left();
        }

        constexpr void push_back(value_type&& value) {
            this->front() = std::move(value);
            this->rotate_left();
        }

        // Overwrites the last element with `value`, and makes it the first,
        // in constant time. `N` must not be 0.
        constexpr void push_front(const value_type& value) {
            this->rotate_right();
            this->front() = value;
        }

        constexpr void push_front(value_type&& value) {
            this->rotate_right();
            this->front() = std::move(value);
        }

        // Moves the elements so the first one is at the start of the buffer,
        // in linear time, and returns them as one contiguous span. Rotating
        // the array afterwards moves its start again.
        constexpr auto make_contiguous() -> std::span<value_type, N> {
            if constexpr (N != 0) {
                std::rotate(
                    this->values,
                    this->values + this->offset,
                    this->values + N
                );
                this->offset = 0;
            }
            return std::span<value_type, N>(this->get_values(), N);
        }

        constexpr void fill(const value_type& value) {
            std::fill_n(this->get_values(), N, value);
        }

        constexpr void swap(circular_array& other) noexcept(
            N == 0 || std::is_nothrow_swappable_v<value_type>
        ) requires (N == 0 || std::is_swappable_v<value_type>) {
            std::swap_ranges(
                this->get_values(),
                this->get_values() + N,
                other.get_values()
            );
            std::swap(this->offset, other.offset);
        }

        // Sorts the elements by `comp`, comparing `proj(element)`. Sorting
        // rearranges every element anyway, so this sorts the buffer in place
        // and resets the start, without rotating first.
        template<
            typename Compare = std::ranges::less,
            typename Projection = std::identity
        >
        requires std::sortable<pointer, Compare, Projection>
        constexpr void sort(Compare comp = {}, Projection proj = {}) {
            std::ranges::sort(
                this->get_values(),
                this->get_values() + N,
                std::move(comp),
                std::move(proj)
            );
            this->offset = 0;
        }

        // Like `sort()`, but keeps equal elements in their current order.
        // That order depends on where the array starts, so this makes the
        // elements contiguous first, in linear time.
        template<
            typename Compare = std::ranges::less,
            typename Projection = std::identity
        >
        requires std::sortable<pointer, Compare, Projection>
        constexpr void stable_sort(Compare comp = {}, Projection proj = {}) {
            const std::span<value_type, N> elements = this->make_contiguous();
            std::ranges::stable_sort(
                elements,
                std::move(comp),
                std::move(proj)
            );
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    // `circular_array{1, 2, 3}` is a `circular_array<int, 3>`. Every value
    // must have the same type.
    template<typename T, typename... U>
    requires (std::same_as<T, U> && ...)
    circular_array(T, U...) -> circular_array<T, 1 + sizeof...(U)>;

    // ── Operators ───────────────────────────────────────────────────────────
    // Compares elements in order from each array's first element, wherever
    // the two arrays start in their buffers.
    template<typename T, std::size_t N>
    requires std::equality_comparable<T>
    [[nodiscard]]
    constexpr auto operator==(
        const circular_array<T, N>& lhs,
        const circular_array<T, N>& rhs
    ) -> bool {
        return std::equal(lhs.begin(), lhs.end(), rhs.begin());
    }

    // Compares element by element, from each array's first element.
    // Elements are ordered with `<=>` when they have it, and otherwise with
    // `<`.
    template<typename T, std::size_t N>
    requires requires(const T& value) {
        { value < value } -> std::convertible_to<bool>;
    }
    [[nodiscard]]
    constexpr auto operator<=>(
        const circular_array<T, N>& lhs,
        const circular_array<T, N>& rhs
    ) {
        return std::lexicographical_compare_three_way(
            lhs.begin(),
            lhs.end(),
            rhs.begin(),
            rhs.end(),
            detail::synth_three_way
        );
    }

    // ── Functions ───────────────────────────────────────────────────────────
    template<typename T, std::size_t N>
    requires (N == 0 || std::is_swappable_v<T>)
    constexpr void swap(
        circular_array<T, N>& lhs,
        circular_array<T, N>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }
} // namespace containers

#endif // CONTAINERS_CIRCULAR_ARRAY_HPP
