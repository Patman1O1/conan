#ifndef CONTAINERS_DETAIL_CIRCULAR_VECTOR_ITERATOR_HPP
#define CONTAINERS_DETAIL_CIRCULAR_VECTOR_ITERATOR_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <compare>
#include <iterator>
#include <type_traits>

// Local Includes

namespace containers {
    // ── Forward Declarations ────────────────────────────────────────────────
    template<typename T, typename Allocator>
    class circular_vector;
} // namespace containers

namespace containers::detail::circular_vector {
    // ── `class iterator` Definition ─────────────────────────────────────────
    // Walks a `circular_vector<T>` in logical order, wrapping from the end of
    // its buffer back to the start. `Const` makes it a `const_iterator`.
    //
    // The iterator refers to the buffer, not to the vector, so it stays valid
    // when the buffer is moved or swapped into another vector. It keeps the
    // position of the first element from when it was made, so anything that
    // moves the start, such as adding or removing elements at the front,
    // invalidates every iterator.
    template<typename T, bool Const>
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
        template<typename, typename>
        friend class ::containers::circular_vector;

        template<typename, bool>
        friend class iterator;

        // ── Fields ──────────────────────────────────────────────────────────
        // The start of the vector's buffer.
        pointer buffer;

        // The number of slots in the buffer.
        std::size_t cap;

        // The slot holding the vector's first element.
        std::size_t start;

        // The logical position, from 0 to the vector's size, which is the end.
        difference_type index;

        // ── Constructors (Private) ──────────────────────────────────────────
        constexpr iterator(
            const pointer buffer,
            const std::size_t cap,
            const std::size_t start,
            const difference_type index
        ) noexcept : buffer(buffer), cap(cap), start(start), index(index) {}

        // ── Methods (Private) ───────────────────────────────────────────────
        // The element at logical position `pos`, which must be less than the
        // vector's size. `start + pos` is then less than `2 * cap`, so
        // subtracting `cap` once wraps it.
        [[nodiscard]]
        constexpr auto address(
            const difference_type pos
        ) const noexcept -> pointer {
            std::size_t i = this->start + static_cast<std::size_t>(pos);
            if (i >= this->cap) {
                i -= this->cap;
            }
            return this->buffer + i;
        }

    public:
        // ── Constructors (Public) ───────────────────────────────────────────
        constexpr iterator() noexcept
            : buffer(nullptr), cap(0), start(0), index(0) {}

        // An `iterator` converts to a `const_iterator`.
        template<bool OtherConst>
        requires (Const && !OtherConst)
        constexpr iterator(
            const iterator<T, OtherConst>& other
        ) noexcept : buffer(other.buffer),
                     cap(other.cap),
                     start(other.start),
                     index(other.index) {}

        // ── Operators ───────────────────────────────────────────────────────
        // Only an iterator to an element may be dereferenced.
        [[nodiscard]]
        constexpr auto operator*() const noexcept -> reference {
            return *this->address(this->index);
        }

        [[nodiscard]]
        constexpr auto operator->() const noexcept -> pointer {
            return this->address(this->index);
        }

        [[nodiscard]]
        constexpr auto operator[](
            const difference_type n
        ) const noexcept -> reference {
            return *this->address(this->index + n);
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

        // Only iterators into the same vector, made since its start last
        // moved, may be subtracted or compared.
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
} // namespace containers::detail::circular_vector

#endif // #ifndef CONTAINERS_DETAIL_CIRCULAR_VECTOR_ITERATOR_HPP
