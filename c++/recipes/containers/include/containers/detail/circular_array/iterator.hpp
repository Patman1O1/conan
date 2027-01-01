#ifndef CONTAINERS_DETAIL_CIRCULAR_ARRAY_ITERATOR_HPP
#define CONTAINERS_DETAIL_CIRCULAR_ARRAY_ITERATOR_HPP

// ISO C Includes
#include <cstddef>
#include <cstdint>

// ISO C++ Includes
#include <compare>
#include <iterator>
#include <type_traits>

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
    class iterator {
    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using iterator_category = std::random_access_iterator_tag;

        using iterator_concept = std::random_access_iterator_tag;

        using value_type = std::remove_cv_t<T>;

        using size_type = std::size_t;

        using difference_type = std::ptrdiff_t;

        using pointer = value_type*;

        using reference = value_type&;

    private:
        // ── Friends ─────────────────────────────────────────────────────────
        template<typename, size_type>
        friend class ::containers::circular_array;

        template<typename, size_type>
        friend class const_iterator;

        // ── Fields ──────────────────────────────────────────────────────────
        // The start of the array's buffer.
        pointer buffer;

        // The slot holding the array's first element.
        size_type start;

        // The logical position, from 0 to `N`; `N` is the end.
        difference_type index;

        // ── Constructors (Private) ──────────────────────────────────────────
        constexpr iterator(
            pointer const buffer,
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
        constexpr iterator() noexcept : buffer(nullptr), start(0), index(0) {}

        constexpr iterator(const iterator&) = default;

        constexpr iterator(iterator&&) noexcept = default;

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~iterator() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(const iterator&) -> iterator& = default;

        constexpr auto operator=(iterator&&) noexcept -> iterator& = default;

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

        constexpr auto operator++() noexcept -> iterator& {
            ++this->index;
            return *this;
        }

        constexpr auto operator++(std::int32_t) noexcept -> iterator {
            auto tmp = *this;
            ++this->index;
            return tmp;
        }

        constexpr auto operator--() noexcept -> iterator& {
            --this->index;
            return *this;
        }

        constexpr auto operator--(std::int32_t) noexcept -> iterator {
            auto tmp = *this;
            --this->index;
            return tmp;
        }

        constexpr auto operator+=(
            const difference_type n
        ) noexcept -> iterator& {
            this->index += n;
            return *this;
        }

        constexpr auto operator-=(
            const difference_type n
        ) noexcept -> iterator& {
            this->index -= n;
            return *this;
        }

        [[nodiscard]]
        friend constexpr auto operator+(
            iterator it,
            const difference_type n
        ) noexcept -> iterator { return it += n; }

        [[nodiscard]]
        friend constexpr auto operator+(
            const difference_type n,
            iterator it
        ) noexcept -> iterator { return it += n; }

        [[nodiscard]]
        friend constexpr auto operator-(
            iterator it,
            const difference_type n
        ) noexcept -> iterator { return it -= n; }

        // Only iterators into the same array, made since its last rotation,
        // may be subtracted or compared.
        [[nodiscard]]
        friend constexpr auto operator-(
            const iterator& lhs,
            const iterator& rhs
        ) noexcept -> difference_type { return lhs.index - rhs.index; }

        [[nodiscard]]
        friend constexpr auto operator==(
            const iterator& lhs,
            const iterator& rhs
        ) noexcept -> bool { return lhs.index == rhs.index; }

        [[nodiscard]]
        friend constexpr auto operator<=>(
            const iterator& lhs,
            const iterator& rhs
        ) noexcept -> std::strong_ordering { return lhs.index <=> rhs.index; }
    };
} // namespace containers::detail::circular_array

#endif // #ifndef CONTAINERS_DETAIL_CIRCULAR_ARRAY_ITERATOR_HPP
