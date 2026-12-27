#ifndef CONTAINERS_CIRCULAR_INPLACE_VECTOR_HPP
#define CONTAINERS_CIRCULAR_INPLACE_VECTOR_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <compare>
#include <concepts>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <new>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>

// Local Includes
#include "containers/detail/circular_inplace_vector/concepts.hpp"
#include "containers/detail/circular_inplace_vector/iterator.hpp"
#include "containers/detail/circular_inplace_vector/optional_reference.hpp"
#include "containers/detail/circular_inplace_vector/slot.hpp"
#include "containers/detail/circular_inplace_vector/storage.hpp"
#include "containers/detail/synth_three_way_fn.hpp"

namespace containers {
    // ── `class circular_inplace_vector` Definition ──────────────────────────
    // A vector of at most `N` elements, stored inside the object, whose first
    // element can be in any slot. It has the interface of C++26's
    // `std::inplace_vector<T, N>`, and can also add and remove elements at
    // the front in constant time.
    //
    // The elements can wrap around the end of the buffer, so they aren't
    // contiguous: iterators are random access only, and there is no `data()`.
    // `make_contiguous()` gives a pointer to them all.
    //
    // Adding an element to a full vector throws `std::bad_alloc`, as the
    // standard requires. `push_back_overwrite()` replaces the oldest element
    // instead.
    //
    // Adding or removing at the back invalidates the same iterators and
    // references as in `std::inplace_vector`. At the front, it invalidates
    // every iterator, but references to the other elements stay valid.
    template<typename T, std::size_t N>
    class circular_inplace_vector {
    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        using size_type = std::size_t;

        using difference_type = std::ptrdiff_t;

        using pointer = value_type*;

        using const_pointer = const value_type*;

        using reference = value_type&;

        using const_reference = const value_type&;

        using iterator =
            detail::circular_inplace_vector::iterator<T, N, false>;

        using const_iterator =
            detail::circular_inplace_vector::iterator<T, N, true>;

        using reverse_iterator = std::reverse_iterator<iterator>;

        using const_reverse_iterator = std::reverse_iterator<const_iterator>;

        // What the `try_` methods return: `std::optional<reference>`, or a
        // stand-in for it where the standard library doesn't have optional
        // references yet.
        using optional_reference =
            detail::circular_inplace_vector::optional_reference<value_type>;

    private:
        // ── Fields ──────────────────────────────────────────────────────────
        // An empty class when `N` is 0.
        [[no_unique_address]]
        detail::circular_inplace_vector::storage<value_type, N> elements;

        // ── Static Methods (Private) ────────────────────────────────────────
        // Throws if a vector can't hold `n` elements.
        static constexpr void check_capacity(const size_type n) {
            if (n > N) [[unlikely]] {
                throw std::bad_alloc();
            }
        }

        // ── Methods (Private) ───────────────────────────────────────────────
        // Destroys elements from the end until `n` are left.
        constexpr void truncate(const size_type n) noexcept {
            while (this->size() > n) {
                this->pop_back();
            }
        }

        // Adds the elements of `[first, last)` at the end. If anything
        // throws, the vector is unchanged.
        template<typename It, typename Sent>
        constexpr void append_from(It first, const Sent last) {
            if constexpr (
                std::forward_iterator<It> ||
                std::sized_sentinel_for<Sent, It>
            ) {
                const auto n = static_cast<size_type>(
                    std::ranges::distance(first, last)
                );
                if (n > N - this->size()) {
                    throw std::bad_alloc();
                }
            }

            const size_type old_size = this->size();
            try {
                for (; first != last; ++first) {
                    this->emplace_back(*first);
                }
            } catch (...) {
                this->truncate(old_size);
                throw;
            }
        }

        // Moves the elements from position `from` on, which were just added,
        // to before position `pos`.
        constexpr auto move_into_place(
            const size_type pos,
            const size_type from
        ) -> iterator {
            const auto first = static_cast<difference_type>(pos);
            const auto middle = static_cast<difference_type>(from);
            if (pos != from) {
                std::rotate(
                    this->begin() + first,
                    this->begin() + middle,
                    this->end()
                );
            }
            return this->begin() + first;
        }

        // Replaces the elements with those of `[first, last)`.
        template<typename It, typename Sent>
        constexpr void assign_from(It first, const Sent last) {
            if constexpr (
                std::forward_iterator<It> ||
                std::sized_sentinel_for<Sent, It>
            ) {
                check_capacity(
                    static_cast<size_type>(std::ranges::distance(first, last))
                );
            }

            size_type i = 0;
            for (; i < this->size() && first != last; ++i, ++first) {
                this->elements.at(i) = *first;
            }
            this->truncate(i);

            for (; first != last; ++first) {
                this->emplace_back(*first);
            }
        }

        // Resizes to `n` elements, making each new one from `args`. If
        // anything throws, the vector is unchanged.
        template<typename... Args>
        constexpr void resize_with(const size_type n, const Args&... args) {
            check_capacity(n);
            const size_type old_size = this->size();
            this->truncate(n);
            try {
                while (this->size() < n) {
                    this->unchecked_emplace_back(args...);
                }
            } catch (...) {
                this->truncate(old_size);
                throw;
            }
        }

    public:
        // ── Constructors ────────────────────────────────────────────────────
        // Trivial when `N` is 0.
        constexpr circular_inplace_vector() noexcept = default;

        // `n` value-initialized elements.
        constexpr explicit circular_inplace_vector(const size_type n)
            : circular_inplace_vector() {
            this->resize(n);
        }

        // `n` copies of `value`.
        constexpr circular_inplace_vector(
            const size_type n,
            const value_type& value
        ) : circular_inplace_vector() {
            this->resize(n, value);
        }

        template<std::input_iterator InputIt>
        constexpr circular_inplace_vector(InputIt first, InputIt last)
            : circular_inplace_vector() {
            this->append_from(std::move(first), std::move(last));
        }

        // A range whose size is known at compile time, and is more than `N`,
        // doesn't compile.
        template<typename R>
        requires detail::circular_inplace_vector::
            container_compatible_range<R, T>
        constexpr circular_inplace_vector(std::from_range_t, R&& range)
            : circular_inplace_vector() {
            if constexpr (requires {
                typename std::bool_constant<(std::ranges::size(range) <= N)>;
            }) {
                static_assert(
                    std::ranges::size(range) <= N,
                    "containers::circular_inplace_vector: range is too long"
                );
            }
            this->append_range(std::forward<R>(range));
        }

        constexpr circular_inplace_vector(
            const std::initializer_list<value_type> values
        ) : circular_inplace_vector() {
            this->append_from(values.begin(), values.end());
        }

        // Trivial if copying a `T` is.
        circular_inplace_vector(const circular_inplace_vector&) requires (
            N == 0 || std::is_trivially_copy_constructible_v<value_type>
        ) = default;

        constexpr circular_inplace_vector(const circular_inplace_vector& other)
            : circular_inplace_vector() {
            this->append_from(other.begin(), other.end());
        }

        // Moves the elements one by one, leaving them moved-from in `other`,
        // which keeps its size. Trivial if moving a `T` is.
        circular_inplace_vector(circular_inplace_vector&&) requires (
            N == 0 || std::is_trivially_move_constructible_v<value_type>
        ) = default;

        constexpr circular_inplace_vector(
            circular_inplace_vector&& other
        ) noexcept(std::is_nothrow_move_constructible_v<value_type>)
            : circular_inplace_vector() {
            this->append_from(
                std::make_move_iterator(other.begin()),
                std::make_move_iterator(other.end())
            );
        }

        // ── Destructor ──────────────────────────────────────────────────────
        ~circular_inplace_vector() requires (
            N == 0 || std::is_trivially_destructible_v<value_type>
        ) = default;

        constexpr ~circular_inplace_vector() { this->clear(); }

        // ── Operators ───────────────────────────────────────────────────────
        auto operator=(
            const circular_inplace_vector&
        ) -> circular_inplace_vector& requires (
            N == 0 ||
            detail::circular_inplace_vector::trivially_copy_assignable<T>
        ) = default;

        constexpr auto operator=(
            const circular_inplace_vector& other
        ) -> circular_inplace_vector& {
            if (this != std::addressof(other)) {
                this->assign_from(other.begin(), other.end());
            }
            return *this;
        }

        auto operator=(
            circular_inplace_vector&&
        ) -> circular_inplace_vector& requires (
            N == 0 ||
            detail::circular_inplace_vector::trivially_move_assignable<T>
        ) = default;

        constexpr auto operator=(circular_inplace_vector&& other) noexcept(
            std::is_nothrow_move_assignable_v<value_type> &&
            std::is_nothrow_move_constructible_v<value_type>
        ) -> circular_inplace_vector& {
            if (this != std::addressof(other)) {
                this->assign_from(
                    std::make_move_iterator(other.begin()),
                    std::make_move_iterator(other.end())
                );
            }
            return *this;
        }

        constexpr auto operator=(
            const std::initializer_list<value_type> values
        ) -> circular_inplace_vector& {
            this->assign_from(values.begin(), values.end());
            return *this;
        }

        // Wraps around: `vec[vec.size() + i]` is `vec[i]`. The vector must
        // not be empty.
        [[nodiscard]]
        constexpr auto operator[](const size_type pos) noexcept -> reference {
            return this->elements.at(
                pos < this->size() ? pos : pos % this->size()
            );
        }

        [[nodiscard]]
        constexpr auto operator[](
            const size_type pos
        ) const noexcept -> const_reference {
            return this->elements.at(
                pos < this->size() ? pos : pos % this->size()
            );
        }

        // ── Static Methods ──────────────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto max_size() noexcept -> size_type { return N; }

        [[nodiscard]]
        static constexpr auto capacity() noexcept -> size_type { return N; }

        // The capacity can't change, so this only throws if `n` is more.
        static constexpr void reserve(const size_type n) { check_capacity(n); }

        // Does nothing, since the capacity can't change.
        static constexpr void shrink_to_fit() noexcept {}

        // ── Methods ─────────────────────────────────────────────────────────
        constexpr void assign(const size_type n, const value_type& value) {
            check_capacity(n);
            std::fill_n(this->begin(), std::min(n, this->size()), value);
            this->resize(n, value);
        }

        template<std::input_iterator InputIt>
        constexpr void assign(InputIt first, InputIt last) {
            this->assign_from(std::move(first), std::move(last));
        }

        constexpr void assign(const std::initializer_list<value_type> values) {
            this->assign_from(values.begin(), values.end());
        }

        template<typename R>
        requires detail::circular_inplace_vector::
            container_compatible_range<R, T>
        constexpr void assign_range(R&& range) {
            if constexpr (std::ranges::sized_range<R>) {
                check_capacity(
                    static_cast<size_type>(std::ranges::size(range))
                );
            }
            this->assign_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        // Unlike `operator[]`, doesn't wrap: an index of `size()` or more
        // throws.
        [[nodiscard]]
        constexpr auto at(const size_type pos) -> reference {
            if (pos >= this->size()) [[unlikely]] {
                throw std::out_of_range(
                    "containers::circular_inplace_vector::at"
                );
            }
            return this->elements.at(pos);
        }

        [[nodiscard]]
        constexpr auto at(const size_type pos) const -> const_reference {
            if (pos >= this->size()) [[unlikely]] {
                throw std::out_of_range(
                    "containers::circular_inplace_vector::at"
                );
            }
            return this->elements.at(pos);
        }

        // Only a non-empty vector has a first element.
        [[nodiscard]]
        constexpr auto front() noexcept -> reference {
            return this->elements.at(0);
        }

        [[nodiscard]]
        constexpr auto front() const noexcept -> const_reference {
            return this->elements.at(0);
        }

        // Only a non-empty vector has a last element.
        [[nodiscard]]
        constexpr auto back() noexcept -> reference {
            return this->elements.at(this->size() - 1);
        }

        [[nodiscard]]
        constexpr auto back() const noexcept -> const_reference {
            return this->elements.at(this->size() - 1);
        }

        [[nodiscard]]
        constexpr auto begin() noexcept -> iterator {
            return iterator(
                this->elements.buffer(),
                this->elements.start(),
                0
            );
        }

        [[nodiscard]]
        constexpr auto begin() const noexcept -> const_iterator {
            return const_iterator(
                this->elements.buffer(),
                this->elements.start(),
                0
            );
        }

        [[nodiscard]]
        constexpr auto cbegin() const noexcept -> const_iterator {
            return this->begin();
        }

        [[nodiscard]]
        constexpr auto end() noexcept -> iterator {
            return this->begin() + static_cast<difference_type>(this->size());
        }

        [[nodiscard]]
        constexpr auto end() const noexcept -> const_iterator {
            return this->begin() + static_cast<difference_type>(this->size());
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

        [[nodiscard]]
        constexpr auto empty() const noexcept -> bool {
            return this->size() == 0;
        }

        [[nodiscard]]
        constexpr auto size() const noexcept -> size_type {
            return this->elements.size();
        }

        // Grows with value-initialized elements, or shrinks from the end. If
        // growing throws, the vector is unchanged.
        constexpr void resize(const size_type n) { this->resize_with(n); }

        constexpr void resize(const size_type n, const value_type& value) {
            this->resize_with(n, value);
        }

        constexpr void clear() noexcept { this->truncate(0); }

        template<typename... Args>
        constexpr auto emplace_back(Args&&... args) -> reference {
            if (this->size() == N) [[unlikely]] {
                throw std::bad_alloc();
            }
            return this->unchecked_emplace_back(std::forward<Args>(args)...);
        }

        constexpr auto push_back(const value_type& value) -> reference {
            return this->emplace_back(value);
        }

        constexpr auto push_back(value_type&& value) -> reference {
            return this->emplace_back(std::move(value));
        }

        // Like `emplace_back()`, but returns nothing instead of throwing when
        // the vector is full, leaving `args` as they were.
        template<typename... Args>
        constexpr auto try_emplace_back(
            Args&&... args
        ) -> optional_reference {
            if (this->size() == N) {
                return std::nullopt;
            }
            return optional_reference(
                this->unchecked_emplace_back(std::forward<Args>(args)...)
            );
        }

        constexpr auto try_push_back(
            const value_type& value
        ) -> optional_reference {
            return this->try_emplace_back(value);
        }

        constexpr auto try_push_back(
            value_type&& value
        ) -> optional_reference {
            return this->try_emplace_back(std::move(value));
        }

        // Like `emplace_back()`, but the vector must not be full.
        template<typename... Args>
        constexpr auto unchecked_emplace_back(Args&&... args) -> reference {
            const size_type n = this->size();
            reference value = this->elements.construct(
                n,
                std::forward<Args>(args)...
            );
            this->elements.set_size(n + 1);
            return value;
        }

        constexpr auto unchecked_push_back(
            const value_type& value
        ) -> reference {
            return this->unchecked_emplace_back(value);
        }

        constexpr auto unchecked_push_back(value_type&& value) -> reference {
            return this->unchecked_emplace_back(std::move(value));
        }

        // If anything throws, the vector is unchanged.
        template<typename R>
        requires detail::circular_inplace_vector::
            container_compatible_range<R, T>
        constexpr void append_range(R&& range) {
            if constexpr (std::ranges::sized_range<R>) {
                const auto n = static_cast<size_type>(
                    std::ranges::size(range)
                );
                if (n > N - this->size()) {
                    throw std::bad_alloc();
                }
            }
            this->append_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        // Only a non-empty vector has a last element to remove.
        constexpr void pop_back() noexcept {
            const size_type last = this->size() - 1;
            this->elements.destroy(last);
            this->elements.set_size(last);
        }

        // Adds an element at the front, in constant time.
        template<typename... Args>
        constexpr auto emplace_front(Args&&... args) -> reference {
            if (this->size() == N) [[unlikely]] {
                throw std::bad_alloc();
            }
            return this->unchecked_emplace_front(std::forward<Args>(args)...);
        }

        constexpr auto push_front(const value_type& value) -> reference {
            return this->emplace_front(value);
        }

        constexpr auto push_front(value_type&& value) -> reference {
            return this->emplace_front(std::move(value));
        }

        // Like `emplace_front()`, but returns nothing instead of throwing
        // when the vector is full, leaving `args` as they were.
        template<typename... Args>
        constexpr auto try_emplace_front(
            Args&&... args
        ) -> optional_reference {
            if (this->size() == N) {
                return std::nullopt;
            }
            return optional_reference(
                this->unchecked_emplace_front(std::forward<Args>(args)...)
            );
        }

        constexpr auto try_push_front(
            const value_type& value
        ) -> optional_reference {
            return this->try_emplace_front(value);
        }

        constexpr auto try_push_front(
            value_type&& value
        ) -> optional_reference {
            return this->try_emplace_front(std::move(value));
        }

        // Like `emplace_front()`, but the vector must not be full.
        template<typename... Args>
        constexpr auto unchecked_emplace_front(Args&&... args) -> reference {
            // Position `N - 1` is the slot just before the first element.
            reference value = this->elements.construct(
                N - 1,
                std::forward<Args>(args)...
            );
            this->elements.advance(N - 1);
            this->elements.set_size(this->size() + 1);
            return value;
        }

        constexpr auto unchecked_push_front(
            const value_type& value
        ) -> reference {
            return this->unchecked_emplace_front(value);
        }

        constexpr auto unchecked_push_front(value_type&& value) -> reference {
            return this->unchecked_emplace_front(std::move(value));
        }

        // Adds the elements of `range` at the front, in the same order. If
        // making one throws, the vector is unchanged.
        template<typename R>
        requires detail::circular_inplace_vector::
            container_compatible_range<R, T>
        constexpr void prepend_range(R&& range) {
            const size_type old_size = this->size();
            this->append_range(std::forward<R>(range));
            this->rotate_right(this->size() - old_size);
        }

        // Only a non-empty vector has a first element to remove.
        constexpr void pop_front() noexcept {
            this->elements.destroy(0);
            this->elements.advance(1);
            this->elements.set_size(this->size() - 1);
        }

        // Adds `value` at the end. If the vector is full, overwrites the
        // first element, the oldest, and makes it the last, so this keeps the
        // latest `N` values pushed. Takes constant time. `N` must not be 0.
        constexpr auto push_back_overwrite(
            const value_type& value
        ) -> reference requires (N != 0) {
            if (this->size() < N) {
                return this->unchecked_push_back(value);
            }
            this->front() = value;
            this->rotate_left();
            return this->back();
        }

        constexpr auto push_back_overwrite(
            value_type&& value
        ) -> reference requires (N != 0) {
            if (this->size() < N) {
                return this->unchecked_push_back(std::move(value));
            }
            this->front() = std::move(value);
            this->rotate_left();
            return this->back();
        }

        // Adds `value` at the front. If the vector is full, overwrites the
        // last element, and makes it the first. Takes constant time. `N` must
        // not be 0.
        constexpr auto push_front_overwrite(
            const value_type& value
        ) -> reference requires (N != 0) {
            if (this->size() < N) {
                return this->unchecked_push_front(value);
            }
            this->back() = value;
            this->rotate_right();
            return this->front();
        }

        constexpr auto push_front_overwrite(
            value_type&& value
        ) -> reference requires (N != 0) {
            if (this->size() < N) {
                return this->unchecked_push_front(std::move(value));
            }
            this->back() = std::move(value);
            this->rotate_right();
            return this->front();
        }

        template<typename... Args>
        constexpr auto emplace(
            const const_iterator position,
            Args&&... args
        ) -> iterator {
            const difference_type pos = position - this->cbegin();

            // The arguments may refer to elements that shifting would move,
            // so make the new element first, at the end.
            this->emplace_back(std::forward<Args>(args)...);
            const iterator it = this->begin() + pos;
            const iterator last = this->end() - 1;
            if (it != last) {
                value_type value = std::move(*last);
                std::move_backward(it, last, this->end());
                *it = std::move(value);
            }
            return it;
        }

        constexpr auto insert(
            const const_iterator position,
            const value_type& value
        ) -> iterator {
            return this->emplace(position, value);
        }

        constexpr auto insert(
            const const_iterator position,
            value_type&& value
        ) -> iterator {
            return this->emplace(position, std::move(value));
        }

        constexpr auto insert(
            const const_iterator position,
            const size_type n,
            const value_type& value
        ) -> iterator {
            const auto pos = static_cast<size_type>(position - this->cbegin());
            const size_type old_size = this->size();
            if (n > N - old_size) {
                throw std::bad_alloc();
            }
            this->resize(old_size + n, value);
            return this->move_into_place(pos, old_size);
        }

        template<std::input_iterator InputIt>
        constexpr auto insert(
            const const_iterator position,
            InputIt first,
            InputIt last
        ) -> iterator {
            const auto pos = static_cast<size_type>(position - this->cbegin());
            const size_type old_size = this->size();
            this->append_from(std::move(first), std::move(last));
            return this->move_into_place(pos, old_size);
        }

        constexpr auto insert(
            const const_iterator position,
            const std::initializer_list<value_type> values
        ) -> iterator {
            return this->insert(position, values.begin(), values.end());
        }

        template<typename R>
        requires detail::circular_inplace_vector::
            container_compatible_range<R, T>
        constexpr auto insert_range(
            const const_iterator position,
            R&& range
        ) -> iterator {
            const auto pos = static_cast<size_type>(position - this->cbegin());
            const size_type old_size = this->size();
            this->append_range(std::forward<R>(range));
            return this->move_into_place(pos, old_size);
        }

        constexpr auto erase(const const_iterator position) -> iterator {
            return this->erase(position, position + 1);
        }

        constexpr auto erase(
            const const_iterator first,
            const const_iterator last
        ) -> iterator {
            const iterator it = this->begin() + (first - this->cbegin());
            if (first != last) {
                const iterator rest = it + (last - first);
                const iterator new_end = std::move(rest, this->end(), it);
                this->truncate(
                    static_cast<size_type>(new_end - this->begin())
                );
            }
            return it;
        }

        // Makes element `k` the first, and moves the ones before it to the
        // end. Wraps, so rotating by `size()` changes nothing. Takes constant
        // time when the vector is full, and otherwise moves `k` or
        // `size() - k` elements, whichever is less.
        constexpr void rotate_left(size_type k = 1) noexcept(
            N == 0 || std::is_nothrow_move_constructible_v<value_type>
        ) {
            const size_type n = this->size();
            if (n == 0) {
                return;
            }

            k %= n;
            if (n == N) {
                this->elements.advance(k);
            } else if (k <= n - k) {
                for (; k != 0; --k) {
                    // There's a free slot, so the element can move there
                    // before leaving its own.
                    this->elements.construct(n, std::move(this->front()));
                    this->elements.destroy(0);
                    this->elements.advance(1);
                }
            } else {
                for (k = n - k; k != 0; --k) {
                    this->elements.construct(N - 1, std::move(this->back()));
                    this->elements.destroy(n - 1);
                    this->elements.advance(N - 1);
                }
            }
        }

        // Moves the first element to position `k`, and the last `k` to the
        // start. Takes as long as `rotate_left()`.
        constexpr void rotate_right(const size_type k = 1) noexcept(
            N == 0 || std::is_nothrow_move_constructible_v<value_type>
        ) {
            const size_type n = this->size();
            if (n != 0) {
                this->rotate_left(n - k % n);
            }
        }

        // Moves the elements, if they wrap around the end of the buffer, so
        // that they don't, in linear time, and returns them as one contiguous
        // span. Changing the vector's size or rotating it can make them wrap
        // again. Unlike everything else here, this can't be used in a
        // constant expression.
        auto make_contiguous() -> std::span<value_type> {
            using slot = detail::circular_inplace_vector::slot<value_type>;
            static_assert(
                sizeof(slot) == sizeof(value_type) &&
                alignof(slot) == alignof(value_type)
            );

            const size_type n = this->size();
            const auto buffer = reinterpret_cast<value_type*>(
                this->elements.buffer()
            );
            const size_type start = this->elements.start();
            if (start <= N - n) {
                return std::span<value_type>(buffer + start, n);
            }

            // Elements `head` on are at the start of the buffer. Move the
            // ones before them, at its end, to just after them. That leaves
            // every element in the first `n` slots, but starting from `head`.
            const size_type head = N - start;
            if (n != N) {
                for (size_type i = 0; i != head; ++i) {
                    this->elements.construct(n, std::move(this->front()));
                    this->elements.destroy(0);
                    this->elements.advance(1);
                }
                std::rotate(buffer, buffer + (n - head), buffer + n);
            } else {
                std::rotate(buffer, buffer + start, buffer + n);
                this->elements.advance(head);
            }
            return std::span<value_type>(buffer, n);
        }

        // Swaps the elements one by one, so each iterator still refers to the
        // same position in the same vector.
        constexpr void swap(circular_inplace_vector& other) noexcept(
            N == 0 || (
                std::is_nothrow_swappable_v<value_type> &&
                std::is_nothrow_move_constructible_v<value_type>
            )
        ) {
            if (this == std::addressof(other)) {
                return;
            }

            const size_type common = std::min(this->size(), other.size());
            std::swap_ranges(
                this->begin(),
                this->begin() + static_cast<difference_type>(common),
                other.begin()
            );

            circular_inplace_vector& longer =
                this->size() > common ? *this : other;
            circular_inplace_vector& shorter =
                this->size() > common ? other : *this;
            for (size_type i = common; i < longer.size(); ++i) {
                shorter.unchecked_emplace_back(
                    std::move(longer.elements.at(i))
                );
            }
            longer.truncate(common);
        }
    };

    // ── Operators ───────────────────────────────────────────────────────────
    // Compares elements in order from each vector's first element, wherever
    // the two vectors start in their buffers.
    template<typename T, std::size_t N>
    requires std::equality_comparable<T>
    [[nodiscard]]
    constexpr auto operator==(
        const circular_inplace_vector<T, N>& lhs,
        const circular_inplace_vector<T, N>& rhs
    ) -> bool {
        return std::equal(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
    }

    // Compares element by element, from each vector's first element.
    // Elements are ordered with `<=>` when they have it, and otherwise with
    // `<`.
    template<typename T, std::size_t N>
    requires requires(const T& value) {
        { value < value } -> std::convertible_to<bool>;
    }
    [[nodiscard]]
    constexpr auto operator<=>(
        const circular_inplace_vector<T, N>& lhs,
        const circular_inplace_vector<T, N>& rhs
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
    constexpr void swap(
        circular_inplace_vector<T, N>& lhs,
        circular_inplace_vector<T, N>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }

    // Removes every element equal to `value`, and returns how many.
    template<typename T, std::size_t N, typename U = T>
    constexpr auto erase(
        circular_inplace_vector<T, N>& vec,
        const U& value
    ) -> typename circular_inplace_vector<T, N>::size_type {
        using size_type = circular_inplace_vector<T, N>::size_type;
        const auto it = std::remove(vec.begin(), vec.end(), value);
        const auto removed = static_cast<size_type>(vec.end() - it);
        vec.erase(it, vec.end());
        return removed;
    }

    // Removes every element for which `pred` is true, and returns how many.
    template<typename T, std::size_t N, typename Predicate>
    constexpr auto erase_if(
        circular_inplace_vector<T, N>& vec,
        Predicate pred
    ) -> typename circular_inplace_vector<T, N>::size_type {
        using size_type = circular_inplace_vector<T, N>::size_type;
        const auto it = std::remove_if(vec.begin(), vec.end(), pred);
        const auto removed = static_cast<size_type>(vec.end() - it);
        vec.erase(it, vec.end());
        return removed;
    }
} // namespace containers

#endif // #ifndef CONTAINERS_CIRCULAR_INPLACE_VECTOR_HPP
