#ifndef CONTAINERS_DETAIL_DEQUE_ITERATOR_HPP
#define CONTAINERS_DETAIL_DEQUE_ITERATOR_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <compare>
#include <iterator>
#include <memory>
#include <type_traits>

// Local Includes
#include "containers/detail/deque/block_size.hpp"

namespace containers {
    // ── Forward Declarations ────────────────────────────────────────────────
    template<typename T, typename Allocator>
    class deque;
} // namespace containers

namespace containers::detail::deque {
    // ── `class iterator` Definition ─────────────────────────────────────────
    // Walks a `deque<T>` from block to block. `Block` is the deque's pointer
    // to a block, and `Const` makes this a `const_iterator`.
    //
    // The iterator refers to the deque's map of blocks, not to the deque, so
    // it stays valid when the map is moved or swapped into another deque. It
    // holds a position in the map, not one counted from the first element, so
    // it also stays valid when elements are removed at either end.
    template<typename T, typename Block, bool Const>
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
        friend class ::containers::deque;

        template<typename, typename, bool>
        friend class iterator;

        // ── Fields ──────────────────────────────────────────────────────────
        // The start of the deque's map of blocks.
        const Block* map;

        // The position in the map's blocks, counted from the start of the
        // first one.
        std::size_t index;

        // ── Constructors (Private) ──────────────────────────────────────────
        constexpr iterator(
            const Block* const map,
            const std::size_t index
        ) noexcept : map(map), index(index) {}

        // ── Methods (Private) ───────────────────────────────────────────────
        // The slot at position `pos`, whose block must exist.
        [[nodiscard]]
        constexpr auto address(
            const std::size_t pos
        ) const noexcept -> pointer {
            constexpr std::size_t size = block_size<value_type>;
            return std::to_address(this->map[pos / size]) + pos % size;
        }

    public:
        // ── Constructors (Public) ───────────────────────────────────────────
        constexpr iterator() noexcept
            : map(nullptr), index(0) {}

        // An `iterator` converts to a `const_iterator`.
        template<bool OtherConst>
        requires (Const && !OtherConst)
        constexpr iterator(
            const iterator<T, Block, OtherConst>& other
        ) noexcept : map(other.map), index(other.index) {}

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
            return *(*this + n);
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
            this->index += static_cast<std::size_t>(n);
            return *this;
        }

        constexpr auto operator-=(const difference_type n) noexcept
            -> iterator& {
            this->index -= static_cast<std::size_t>(n);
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

        // Only iterators into the same deque may be subtracted or compared.
        [[nodiscard]]
        friend constexpr auto operator-(
            const iterator& lhs,
            const iterator& rhs
        ) noexcept -> difference_type {
            return static_cast<difference_type>(lhs.index - rhs.index);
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
} // namespace containers::detail::deque

#endif // #ifndef CONTAINERS_DETAIL_DEQUE_ITERATOR_HPP
