#ifndef CONTAINERS_DETAIL_LIST_CONST_ITERATOR_HPP
#define CONTAINERS_DETAIL_LIST_CONST_ITERATOR_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <stdexcept>

// Local Includes
#include "containers/detail/list/iterator.hpp"
#include "containers/detail/list/node.hpp"
#include "containers/detail/list/node_base.hpp"

namespace containers {
    // ── `class list` Forward Declaration ────────────────────────────────────
    template<typename, typename>
    class list;
} // namespace containers

namespace containers::detail::list {
    // ── `class const_iterator` Definition ───────────────────────────────────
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
        friend class containers::list<value_type, allocator_type>;

        // ── Fields ──────────────────────────────────────────────────────────
        // Not const, so list can modify the list at this position
        node_base* node_;

        // ── Constructor (Private) ───────────────────────────────────────────
        explicit constexpr const_iterator(
            node_base* const node
        ) noexcept : node_(node) {}

    public:
        // ── Constructors (Public) ───────────────────────────────────────────
        constexpr const_iterator() noexcept : node_(nullptr) {}

        // Intentionally implicit: iterator -> const_iterator
        constexpr const_iterator(
            const iterator<value_type, allocator_type>& other
        ) noexcept : node_(other.node_) {}

        // ── Operators ───────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto operator==(
            const const_iterator&
        ) const noexcept -> bool = default;

        constexpr auto operator++() noexcept -> const_iterator& {
            if (this->has_value()) {
                this->node_ = this->node_->next;
            }
            return *this;
        }

        constexpr auto operator++(int) noexcept -> const_iterator {
            const_iterator tmp = *this;
            ++*this;
            return tmp;
        }

        constexpr auto operator--() noexcept -> const_iterator& {
            if (this->node_ != nullptr && this->node_->has_prev()) {
                this->node_ = this->node_->prev;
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
        // Whether this refers to an element. Only the end of a list has a node
        // with nothing after it.
        [[nodiscard]]
        constexpr auto has_value() const noexcept -> bool {
            return this->node_ != nullptr && this->node_->has_next();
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
} // namespace containers::detail::list

#endif // #ifndef CONTAINERS_DETAIL_LIST_CONST_ITERATOR_HPP
