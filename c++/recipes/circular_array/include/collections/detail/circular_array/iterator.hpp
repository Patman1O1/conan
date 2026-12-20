#ifndef COLLECTIONS_DETAIL_CIRCULAR_ARRAY_ITERATOR_HPP
#define COLLECTIONS_DETAIL_CIRCULAR_ARRAY_ITERATOR_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <compare>
#include <iterator>
#include <memory>
#include <type_traits>

// Local Includes

namespace collections {
    // ── Forward Declarations ────────────────────────────────────────────────
    template<typename T, std::size_t N>
    class circular_array;
} // namespace collections

namespace collections::detail::circular_array {
    // ── `class iterator` Definition ─────────────────────────────────────────
    // Walks a `circular_array<T, N>` in logical order, wrapping from the end
    // of its buffer back to the start. `Const` makes it a `const_iterator`.
    //
    // The iterator keeps the array's offset from when it was made, so
    // rotating the array invalidates its iterators.
    template<typename T, std::size_t N, bool Const>
    class iterator {
    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using iterator_category = std::random_access_iterator_tag;

        using iterator_concept = std::random_access_iterator_tag;

        using value_type = std::remove_cv_t<T>;

        using difference_type = std::ptrdiff_t;

        using pointer = std::conditional_t<Const, const T*, T*>;

        using reference = std::conditional_t<Const, const T&, T&>;

    private:
        // ── Friends ─────────────────────────────────────────────────────────
        template<typename, std::size_t>
        friend class ::collections::circular_array;

        template<typename, std::size_t, bool>
        friend class iterator;

        // ── Fields ──────────────────────────────────────────────────────────
        // The start of the array's buffer.
        pointer buffer;

        // The slot holding the array's first element.
        std::size_t start;

        // The logical position, from 0 to `N`; `N` is the end.
        difference_type index;

        // ── Constructors (Private) ──────────────────────────────────────────
        constexpr iterator(
            const pointer buffer,
            const std::size_t start,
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
            std::size_t i = this->start + static_cast<std::size_t>(pos);
            if (i >= N) {
                i -= N;
            }
            return this->buffer + i;
        }

    public:
        // ── Constructors (Public) ───────────────────────────────────────────
        constexpr iterator() noexcept : buffer(nullptr), start(0), index(0) {}

        // An `iterator` converts to a `const_iterator`.
        template<bool OtherConst>
        requires (Const && !OtherConst)
        constexpr iterator(
            const iterator<T, N, OtherConst>& other
        ) noexcept : buffer(other.buffer),
                     start(other.start),
                     index(other.index) {}

        // ── Operators ───────────────────────────────────────────────────────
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

        constexpr auto operator++(int) noexcept -> iterator {
            iterator tmp = *this;
            ++this->index;
            return tmp;
        }

        constexpr auto operator--() noexcept -> iterator& {
            --this->index;
            return *this;
        }

        constexpr auto operator--(int) noexcept -> iterator {
            iterator tmp = *this;
            --this->index;
            return tmp;
        }

        constexpr auto operator+=(const difference_type n) noexcept
            -> iterator& {
            this->index += n;
            return *this;
        }

        constexpr auto operator-=(const difference_type n) noexcept
            -> iterator& {
            this->index -= n;
            return *this;
        }

        // ── Friend Functions ────────────────────────────────────────────────
        [[nodiscard]]
        friend constexpr auto operator+(
            iterator it,
            const difference_type n
        ) noexcept -> iterator {
            return it += n;
        }

        [[nodiscard]]
        friend constexpr auto operator+(
            const difference_type n,
            iterator it
        ) noexcept -> iterator {
            return it += n;
        }

        [[nodiscard]]
        friend constexpr auto operator-(
            iterator it,
            const difference_type n
        ) noexcept -> iterator {
            return it -= n;
        }

        // Only iterators into the same array, made since its last rotation,
        // may be subtracted or compared.
        [[nodiscard]]
        friend constexpr auto operator-(
            const iterator& lhs,
            const iterator& rhs
        ) noexcept -> difference_type {
            return lhs.index - rhs.index;
        }

        [[nodiscard]]
        friend constexpr auto operator==(
            const iterator& lhs,
            const iterator& rhs
        ) noexcept -> bool {
            return lhs.index == rhs.index;
        }

        [[nodiscard]]
        friend constexpr auto operator<=>(
            const iterator& lhs,
            const iterator& rhs
        ) noexcept -> std::strong_ordering {
            return lhs.index <=> rhs.index;
        }
    };
} // namespace collections::detail::circular_array

#endif // #ifndef COLLECTIONS_DETAIL_CIRCULAR_ARRAY_ITERATOR_HPP
