#ifndef CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_ITERATOR_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_ITERATOR_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <stdexcept>

// Local Includes
#include "containers/detail/intrusive_avl_tree/algorithms.hpp"
#include "containers/detail/intrusive_avl_tree/hook_access.hpp"
#include "containers/detail/intrusive_avl_tree/hook_base.hpp"

namespace containers {
    // ── `class intrusive_avl_tree` Forward Declaration ──────────────────────
    template<typename, typename, typename>
    class intrusive_avl_tree;
} // namespace containers

namespace containers::detail::intrusive_avl_tree {
    // ── `class const_iterator` Forward Declaration ──────────────────────────
    template<typename, typename>
    class const_iterator;

    // ── `class iterator` Definition ─────────────────────────────────────────
    // The elements belong to the caller, so this allows changing them, but not
    // in a way that puts them out of order. It doesn't depend on the tree's
    // comparator, so it stays valid when `merge` moves its element to a tree
    // with another one.
    template<typename T, typename Tag = void>
    class iterator {
    public:
        // ── Type Aliases (Public) ───────────────────────────────────────────
        using value_type = T;

        using difference_type = std::ptrdiff_t;

        using tag_type = Tag;

        using reference = value_type&;

        using pointer = value_type*;

        using iterator_category = std::bidirectional_iterator_tag;

        using iterator_concept = std::bidirectional_iterator_tag;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using access = hook_access<value_type, tag_type>;

        // ── Friends ─────────────────────────────────────────────────────────
        template<typename, typename, typename>
        friend class containers::intrusive_avl_tree;

        template<typename, typename>
        friend class const_iterator;

        // ── Fields ──────────────────────────────────────────────────────────
        hook_base* node_;

        // ── Constructor (Private) ───────────────────────────────────────────
        explicit constexpr iterator(
            hook_base* const node
        ) noexcept : node_(node) {}

    public:
        // ── Constructors (Public) ───────────────────────────────────────────
        constexpr iterator() noexcept : node_(nullptr) {}

        // ── Operators ───────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto operator==(
            const iterator&
        ) const noexcept -> bool = default;

        constexpr auto operator++() noexcept -> iterator& {
            if (this->has_value()) {
                this->node_ = algorithms::next(this->node_);
            }
            return *this;
        }

        constexpr auto operator++(int) noexcept -> iterator {
            iterator tmp = *this;
            ++*this;
            return tmp;
        }

        constexpr auto operator--() noexcept -> iterator& {
            if (this->node_ == nullptr) {
                return *this;
            }

            hook_base* const previous = algorithms::prev(this->node_);
            if (previous != nullptr) {
                this->node_ = previous;
            }
            return *this;
        }

        constexpr auto operator--(int) noexcept -> iterator {
            iterator tmp = *this;
            --*this;
            return tmp;
        }

        [[nodiscard]]
        constexpr auto operator*() const noexcept -> reference {
            return access::to_value(this->node_);
        }

        [[nodiscard]]
        constexpr auto operator->() const noexcept -> pointer {
            return std::addressof(**this);
        }

        // ── Methods ─────────────────────────────────────────────────────────
        // Whether this refers to an element. Only the end of a tree and
        // elements that were erased have a node with no parent.
        [[nodiscard]]
        constexpr auto has_value() const noexcept -> bool {
            return this->node_ != nullptr && this->node_->links_.has_parent();
        }

        [[nodiscard]]
        constexpr auto value() const -> reference {
            if (!this->has_value()) {
                throw std::runtime_error("Cannot dereference end iterator");
            }
            return **this;
        }

        [[nodiscard]]
        constexpr auto try_value(
        ) const noexcept
        -> std::optional<std::reference_wrapper<value_type>> {
            if (!this->has_value()) {
                return std::nullopt;
            }
            return **this;
        }

        [[nodiscard]]
        constexpr auto next() -> reference {
            reference current = this->value();
            ++*this;
            return current;
        }

        [[nodiscard]]
        constexpr auto try_next(
        ) noexcept
        -> std::optional<std::reference_wrapper<value_type>> {
            auto current = this->try_value();
            ++*this;
            return current;
        }
    };
} // namespace containers::detail::intrusive_avl_tree

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_ITERATOR_HPP
