#ifndef CONTAINERS_DETAIL_CIRCULAR_ARRAY_CONST_ITERATOR_HPP
#define CONTAINERS_DETAIL_CIRCULAR_ARRAY_CONST_ITERATOR_HPP

// ISO C Includes
#include <cstddef>
#include <cstdint>

// ISO C++ Includes
#include <compare>
#include <iterator>
#include <type_traits>

// Local Includes
#include "containers/detail/circular_array/iterator.hpp"

namespace containers {
    // ── Forward Declarations ────────────────────────────────────────────────
    template<typename T, std::size_t N>
    class circular_array;
} // namespace containers

namespace containers::detail::circular_array {
    // ── `class iterator` Definition ─────────────────────────────────────────
    // Walks a `circular_array<T, N>` in logical order, wrapping from the end
    // of its buffer back to the start.
    //
    // The iterator keeps the array's offset from when it was made, so
    // rotating the array invalidates its iterators.
    template<typename T, std::size_t N>
    class const_iterator {
    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using iterator_category = std::random_access_iterator_tag;

        using iterator_concept = std::random_access_iterator_tag;

        using size_type = std::size_t;

        using value_type = std::remove_cv_t<T>;

        using difference_type = std::ptrdiff_t;

        using pointer = const value_type*;

        using reference = const value_type&;

    private:
        // ── Friends ─────────────────────────────────────────────────────────
        template<typename, size_type>
        friend class ::containers::circular_array;

        template<typename, size_type>
        friend class iterator;

        // ── Fields ──────────────────────────────────────────────────────────
        // The start of the array's buffer.
        pointer buffer;

        // The slot holding the array's first element.
        size_type start;

        // The logical position, from 0 to `N`; `N` is the end.
        difference_type index;

        // ── Constructors (Private) ──────────────────────────────────────────
        constexpr const_iterator(
            const pointer buffer,
            const size_type start,
            const difference_type index
        ) noexcept : buffer(buffer), start(start), index(index) {}

        // ── Methods (Private) ───────────────────────────────────────────────
        // The slot holding logical position `pos`, which must be less than
        // `N`. `start + pos` is then less than `2 * N`, so subtracting `N`
        // once wraps it.
        [[nodiscard]]
        constexpr auto slot(
            const difference_type pos
        ) const noexcept -> pointer {
            size_type i = this->start + static_cast<size_type>(pos);
            if (i >= N) {
                i -= N;
            }
            return this->buffer + i;
        }

    public:
        // ── Constructors (Public) ───────────────────────────────────────────
        constexpr const_iterator(
        ) noexcept : buffer(nullptr), start(0), index(0) {}

        // An `iterator` converts to a `const_iterator`.
        constexpr const_iterator(
            const iterator<T, N>& other
        ) noexcept : buffer(other.buffer),
                     start(other.start),
                     index(other.index) {}

        constexpr const_iterator(const const_iterator&) = default;

        constexpr const_iterator(const_iterator&&) noexcept = default;

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~const_iterator() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const const_iterator&
        ) -> const_iterator& = default;

        constexpr auto operator=(
            const_iterator&&
        ) noexcept -> const_iterator& = default;

        // Only an iterator to an element may be dereferenced.
        [[nodiscard]]
        constexpr auto operator*() const noexcept -> reference {
            return *this->slot(this->index);
        }

        [[nodiscard]]
        constexpr auto operator->() const noexcept -> pointer {
            return this->slot(this->index);
        }

        [[nodiscard]]
        constexpr auto operator[](
            const difference_type n
        ) const noexcept -> reference {
            return *this->slot(this->index + n);
        }

        constexpr auto operator++() noexcept -> const_iterator& {
            ++this->index;
            return *this;
        }

        constexpr auto operator++(std::int32_t) noexcept -> const_iterator {
            auto tmp = *this;
            ++this->index;
            return tmp;
        }

        constexpr auto operator--() noexcept -> const_iterator& {
            --this->index;
            return *this;
        }

        constexpr auto operator--(std::int32_t) noexcept -> const_iterator {
            auto tmp = *this;
            --this->index;
            return tmp;
        }

        constexpr auto operator+=(
            const difference_type n
        ) noexcept -> const_iterator& {
            this->index += n;
            return *this;
        }

        constexpr auto operator-=(
            const difference_type n
        ) noexcept -> const_iterator& {
            this->index -= n;
            return *this;
        }

        [[nodiscard]]
        friend constexpr auto operator+(
            const_iterator it,
            const difference_type n
        ) noexcept -> const_iterator { return it += n; }

        [[nodiscard]]
        friend constexpr auto operator+(
            const difference_type n,
            const_iterator it
        ) noexcept -> const_iterator { return it += n; }

        [[nodiscard]]
        friend constexpr auto operator-(
            const_iterator it,
            const difference_type n
        ) noexcept -> const_iterator { return it -= n; }

        // Only iterators into the same array, made since its last rotation,
        // may be subtracted or compared.
        [[nodiscard]]
        friend constexpr auto operator-(
            const const_iterator& lhs,
            const const_iterator& rhs
        ) noexcept -> difference_type { return lhs.index - rhs.index; }

        [[nodiscard]]
        friend constexpr auto operator==(
            const const_iterator& lhs,
            const const_iterator& rhs
        ) noexcept -> bool { return lhs.index == rhs.index; }

        [[nodiscard]]
        friend constexpr auto operator<=>(
            const const_iterator& lhs,
            const const_iterator& rhs
        ) noexcept -> std::strong_ordering { return lhs.index <=> rhs.index; }
    };
} // namespace containers::detail::circular_array

#endif // CONTAINERS_DETAIL_CIRCULAR_ARRAY_CONST_ITERATOR_HPP