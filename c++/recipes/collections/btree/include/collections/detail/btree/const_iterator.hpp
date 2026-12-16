#ifndef COLLECTIONS_DETAIL_BTREE_CONST_ITERATOR_HPP
#define COLLECTIONS_DETAIL_BTREE_CONST_ITERATOR_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <functional>
#include <iterator>
#include <memory>
#include <optional>

// Local Includes
#include "collections/detail/btree/iterator.hpp"
#include "collections/detail/btree/node.hpp"
#include "collections/detail/btree/node_base.hpp"

namespace collections {
    // ── Forward Declarations ────────────────────────────────────────────────
    template<typename T, typename Compare, typename Allocator>
    class btree;
} // namespace collections

namespace collections::detail::btree {
    // ── `class const_iterator` Definition ───────────────────────────────────
    // Walks a tree's elements in order, as `iterator` does, and can be made
    // from one. The end of a tree is a null node, so the iterator also points
    // at the tree's record of its largest element, which stepping back from
    // the end lands on.
    template<typename T, typename Allocator>
    class const_iterator {
    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using iterator_category = std::bidirectional_iterator_tag;

        using iterator_concept = std::bidirectional_iterator_tag;

        using value_type = T;

        using size_type = std::size_t;

        using difference_type = std::ptrdiff_t;

        using reference = const value_type&;

        using const_reference = const value_type&;

        using pointer = std::allocator_traits<Allocator>::const_pointer;

        using const_pointer = std::allocator_traits<Allocator>::const_pointer;

    private:
        // ── Friends ─────────────────────────────────────────────────────────
        template<typename, typename, typename>
        friend class ::collections::btree;

        // ── Fields ──────────────────────────────────────────────────────────
        // An element's node, or null for the end of a tree and for a
        // default-constructed iterator.
        struct node_base* current;

        // The tree's field holding its largest element, which is null while
        // the tree is empty. The iterator points at the field rather than
        // copying it, so inserting a new largest element doesn't leave it
        // stale. Null for a default-constructed iterator.
        struct node_base* const* max_node;

        // ── Constructors (Private) ──────────────────────────────────────────
        constexpr const_iterator(
            struct node_base* const current,
            struct node_base* const* const max_node
        ) noexcept : current(current), max_node(max_node) {}

        // ── Static Methods (Private) ────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto value_of(
            const struct node_base* const ptr
        ) noexcept -> reference {
            return static_cast<const struct node<value_type>*>(ptr)->value;
        }

    public:
        // ── Constructors (Public) ───────────────────────────────────────────
        constexpr const_iterator() noexcept : current(nullptr),
                                              max_node(nullptr) {}

        constexpr const_iterator(
            const class iterator<T, Allocator>& it
        ) noexcept : current(it.current), max_node(it.max_node) {}

        constexpr const_iterator(
            const class const_iterator&
        ) noexcept = default;

        constexpr const_iterator(class const_iterator&&) noexcept = default;

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~const_iterator() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const class const_iterator&
        ) noexcept -> class const_iterator& = default;

        constexpr auto operator=(
            class const_iterator&&
        ) noexcept -> class const_iterator& = default;

        [[nodiscard]]
        constexpr auto operator==(
            const class const_iterator& other
        ) const noexcept -> bool {
            return this->current == other.current;
        }

        // Only an iterator to an element may be dereferenced.
        [[nodiscard]]
        constexpr auto operator*() const noexcept -> reference {
            return value_of(this->current);
        }

        [[nodiscard]]
        constexpr auto operator->() const noexcept -> pointer {
            return std::addressof(value_of(this->current));
        }

        // Incrementing the largest element yields the end.
        constexpr auto operator++() noexcept -> class const_iterator& {
            this->current = node_base::inorder_successor(this->current);
            return *this;
        }

        constexpr auto operator++(int) noexcept -> class const_iterator {
            class const_iterator tmp = *this;
            ++*this;
            return tmp;
        }

        // Decrementing the end yields the largest element in constant time,
        // so only a non-empty tree's end may be decremented.
        constexpr auto operator--() noexcept -> class const_iterator& {
            if (this->current == nullptr) {
                this->current = *this->max_node;
            } else {
                this->current = node_base::inorder_predecessor(this->current);
            }
            return *this;
        }

        constexpr auto operator--(int) noexcept -> class const_iterator {
            class const_iterator tmp = *this;
            --*this;
            return tmp;
        }

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto value() const noexcept -> std::optional<
            std::reference_wrapper<const value_type>
        > {
            if (!this->has_value()) {
                return std::nullopt;
            }
            return std::cref(value_of(this->current));
        }

        [[nodiscard]]
        constexpr auto has_value() const noexcept -> bool {
            return this->current != nullptr;
        }
    };
} // namespace collections::detail::btree

#endif // #ifndef COLLECTIONS_DETAIL_BTREE_CONST_ITERATOR_HPP
