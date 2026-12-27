#ifndef CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_CONST_ITERATOR_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_CONST_ITERATOR_HPP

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
#include "containers/detail/intrusive_avl_tree/iterator.hpp"

namespace containers {
    // ── `class intrusive_avl_tree` Forward Declaration ──────────────────────
    template<typename, typename, typename>
    class intrusive_avl_tree;
} // namespace containers

namespace containers::detail::intrusive_avl_tree {
    // ── `class const_iterator` Definition ───────────────────────────────────
    // Like `iterator`, but doesn't allow changing the elements.
    template<typename T, typename Tag = void>
    class const_iterator {
    public:
        // ── Type Aliases (Public) ───────────────────────────────────────────
        using value_type = T;

        using difference_type = std::ptrdiff_t;

        using tag_type = Tag;

        using reference = const value_type&;

        using pointer = const value_type*;

        using iterator_category = std::bidirectional_iterator_tag;

        using iterator_concept = std::bidirectional_iterator_tag;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using access = hook_access<value_type, tag_type>;

        // ── Friends ─────────────────────────────────────────────────────────
        template<typename, typename, typename>
        friend class containers::intrusive_avl_tree;

        // ── Fields ──────────────────────────────────────────────────────────
        // Not const, so a tree can modify itself at this position
        hook_base* node_;

        // ── Constructor (Private) ───────────────────────────────────────────
        explicit constexpr const_iterator(
            hook_base* const node
        ) noexcept : node_(node) {}

    public:
        // ── Constructors (Public) ───────────────────────────────────────────
        constexpr const_iterator() noexcept : node_(nullptr) {}

        // Intentionally implicit: iterator -> const_iterator
        constexpr const_iterator(
            const iterator<value_type, tag_type>& other
        ) noexcept : node_(other.node_) {}

        // ── Operators ───────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto operator==(
            const const_iterator&
        ) const noexcept -> bool = default;

        constexpr auto operator++() noexcept -> const_iterator& {
            if (this->has_value()) {
                this->node_ = algorithms::next(this->node_);
            }
            return *this;
        }

        constexpr auto operator++(int) noexcept -> const_iterator {
            const_iterator tmp = *this;
            ++*this;
            return tmp;
        }

        constexpr auto operator--() noexcept -> const_iterator& {
            if (this->node_ == nullptr) {
                return *this;
            }

            hook_base* const previous = algorithms::prev(this->node_);
            if (previous != nullptr) {
                this->node_ = previous;
            }
            return *this;
        }

        constexpr auto operator--(int) noexcept -> const_iterator {
            const_iterator tmp = *this;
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
        -> std::optional<std::reference_wrapper<const value_type>> {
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
        -> std::optional<std::reference_wrapper<const value_type>> {
            auto current = this->try_value();
            ++*this;
            return current;
        }
    };
} // namespace containers::detail::intrusive_avl_tree

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_CONST_ITERATOR_HPP
