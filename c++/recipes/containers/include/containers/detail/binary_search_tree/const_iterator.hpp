#ifndef CONTAINERS_DETAIL_BINARY_SEARCH_TREE_CONST_ITERATOR_HPP
#define CONTAINERS_DETAIL_BINARY_SEARCH_TREE_CONST_ITERATOR_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <stdexcept>

// Local Includes
#include "containers/detail/binary_search_tree/node.hpp"
#include "containers/detail/binary_search_tree/node_base.hpp"

namespace containers {
    // ── `class binary_search_tree` Forward Declaration ──────────────────────
    template<typename, typename, typename>
    class binary_search_tree;
} // namespace containers

namespace containers::detail::binary_search_tree {
    // ── `class const_iterator` Definition ───────────────────────────────────
    // A tree's only iterator type. Changing an element could put it out of
    // order, so there is no iterator that allows it. It doesn't depend on the
    // tree's comparator, so it stays valid when `merge` moves its element to
    // a tree with another one.
    template<typename T, typename Allocator = std::allocator<T>>
    class const_iterator {
    public:
        // ── Type Aliases (Public) ───────────────────────────────────────────
        using value_type = T;

        using difference_type = std::ptrdiff_t;

        using allocator_type = Allocator;

        using ator_traits = std::allocator_traits<allocator_type>;

        using reference = const value_type&;

        using pointer = typename ator_traits::const_pointer;

        using iterator_category = std::bidirectional_iterator_tag;

        using iterator_concept = std::bidirectional_iterator_tag;

    private:
        // ── Friends ─────────────────────────────────────────────────────────
        template<typename, typename, typename>
        friend class containers::binary_search_tree;

        // ── Fields ──────────────────────────────────────────────────────────
        // Not const, so a tree can modify itself at this position
        node_base* node_;

        // ── Constructor (Private) ───────────────────────────────────────────
        explicit constexpr const_iterator(
            node_base* const node
        ) noexcept : node_(node) {}

    public:
        // ── Constructors (Public) ───────────────────────────────────────────
        constexpr const_iterator() noexcept : node_(nullptr) {}

        // ── Operators ───────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto operator==(
            const const_iterator&
        ) const noexcept -> bool = default;

        constexpr auto operator++() noexcept -> const_iterator& {
            if (this->has_value()) {
                this->node_ = this->node_->next();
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

            node_base* const previous = this->node_->prev();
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
            return static_cast<const node<value_type>*>(this->node_)->value;
        }

        [[nodiscard]]
        constexpr auto operator->() const noexcept -> pointer {
            return std::pointer_traits<pointer>::pointer_to(**this);
        }

        // ── Methods ─────────────────────────────────────────────────────────
        // Whether this refers to an element. Only the end of a tree has a node
        // with no parent.
        [[nodiscard]]
        constexpr auto has_value() const noexcept -> bool {
            return this->node_ != nullptr && this->node_->has_parent();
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
} // namespace containers::detail::binary_search_tree

#endif // #ifndef CONTAINERS_DETAIL_BINARY_SEARCH_TREE_CONST_ITERATOR_HPP
