#ifndef CONTAINERS_DETAIL_INTRUSIVE_BINARY_SEARCH_TREE_CONST_ITERATOR_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_BINARY_SEARCH_TREE_CONST_ITERATOR_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <stdexcept>

// Local Includes
#include "containers/detail/intrusive_binary_search_tree/hook.hpp"
#include "containers/detail/intrusive_binary_search_tree/iterator.hpp"
#include "containers/detail/intrusive_binary_search_tree/links.hpp"

namespace containers {
    // ── `class intrusive_binary_search_tree` Forward Declaration ────────────
    template<typename, typename, typename>
    class intrusive_binary_search_tree;
} // namespace containers

namespace containers::detail::intrusive_binary_search_tree {
    // ── `class const_iterator` Definition ───────────────────────────────────
    // Refers to an element that can't be changed through it.
    // It doesn't depend on the tree's comparator, so it stays valid when
    // `merge` moves its element to a tree with another one.
    template<typename T, typename Tag = void>
    class const_iterator {
    public:
        // ── Type Aliases (Public) ───────────────────────────────────────────
        using value_type = T;

        using difference_type = std::ptrdiff_t;

        using reference = const value_type&;

        using pointer = const value_type*;

        using iterator_category = std::bidirectional_iterator_tag;

        using iterator_concept = std::bidirectional_iterator_tag;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using hook_type = intrusive_binary_search_tree_hook<Tag>;

        // ── Friends ─────────────────────────────────────────────────────────
        template<typename, typename, typename>
        friend class containers::intrusive_binary_search_tree;

        // ── Fields ──────────────────────────────────────────────────────────
        // Not const, so a tree can modify itself at this position
        hook_type* hook_;

        // ── Constructor (Private) ───────────────────────────────────────────
        explicit constexpr const_iterator(
            hook_type* const hook
        ) noexcept : hook_(hook) {}

    public:
        // ── Constructors (Public) ───────────────────────────────────────────
        constexpr const_iterator() noexcept : hook_(nullptr) {}

        constexpr const_iterator(
            const iterator<T, Tag>& other
        ) noexcept : hook_(other.hook_) {}

        // ── Operators ───────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto operator==(
            const const_iterator&
        ) const noexcept -> bool = default;

        constexpr auto operator++() noexcept -> const_iterator& {
            if (this->has_value()) {
                this->hook_ = links<hook_type>::next(this->hook_);
            }
            return *this;
        }

        constexpr auto operator++(int) noexcept -> const_iterator {
            const_iterator tmp = *this;
            ++*this;
            return tmp;
        }

        constexpr auto operator--() noexcept -> const_iterator& {
            if (this->hook_ == nullptr) {
                return *this;
            }

            hook_type* const previous = links<hook_type>::prev(this->hook_);
            if (previous != nullptr) {
                this->hook_ = previous;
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
            return static_cast<reference>(*this->hook_);
        }

        [[nodiscard]]
        constexpr auto operator->() const noexcept -> pointer {
            return std::addressof(**this);
        }

        // ── Methods ─────────────────────────────────────────────────────────
        // Whether this refers to an element. Only the end of a tree has a hook
        // that isn't linked to a parent.
        [[nodiscard]]
        constexpr auto has_value() const noexcept -> bool {
            return this->hook_ != nullptr && this->hook_->is_linked();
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
} // namespace containers::detail::intrusive_binary_search_tree

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_BINARY_SEARCH_TREE_CONST_ITERATOR_HPP
