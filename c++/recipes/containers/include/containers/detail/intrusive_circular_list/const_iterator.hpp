#ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_CONST_ITERATOR_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_CONST_ITERATOR_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <stdexcept>

// Local Includes
#include "containers/detail/intrusive_circular_list/iterator.hpp"
#include "containers/detail/intrusive_circular_list/hook_traits.hpp"
#include "containers/detail/intrusive_circular_list/node_base.hpp"
#include "containers/detail/intrusive_circular_list/sentinel.hpp"

namespace containers {
    // ── `class intrusive_circular_list` Forward Declaration ─────────────────
    template<typename, typename>
    class intrusive_circular_list;
} // namespace containers

namespace containers::detail::intrusive_circular_list {
    // ── `class const_iterator` Definition ───────────────────────────────────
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
        // ── Friends ─────────────────────────────────────────────────────────
        friend class containers::intrusive_circular_list<value_type, tag_type>;

        // ── Fields ──────────────────────────────────────────────────────────
        // Not const, so intrusive_circular_list can modify the list at this
        // position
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
            const iterator<value_type, tag_type>& other
        ) noexcept : node_(other.node_) {}

        // ── Operators ───────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto operator==(
            const const_iterator&
        ) const noexcept -> bool = default;

        // Goes around: incrementing the end gives the first element, or the
        // end again if the list is empty.
        constexpr auto operator++() noexcept -> const_iterator& {
            if (this->node_ != nullptr) {
                this->node_ = next_around(this->node_);
            }
            return *this;
        }

        constexpr auto operator++(int) noexcept -> const_iterator {
            const_iterator tmp = *this;
            ++*this;
            return tmp;
        }

        // Goes around too: decrementing the first element gives the end, and
        // decrementing the end gives the last element.
        constexpr auto operator--() noexcept -> const_iterator& {
            if (this->node_ != nullptr && this->node_->links_.has_prev()) {
                this->node_ = this->node_->links_.prev;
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
            return hook_traits<value_type, tag_type>::to_value(this->node_);
        }

        [[nodiscard]]
        constexpr auto operator->() const noexcept -> pointer {
            return std::addressof(**this);
        }

        // ── Methods ─────────────────────────────────────────────────────────
        // Whether this refers to an element. Only the end of a list has a node
        // with nothing after it.
        [[nodiscard]]
        constexpr auto has_value() const noexcept -> bool {
            return this->node_ != nullptr && this->node_->links_.has_next();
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

        // At the end, returns nothing and moves on to the first element, so
        // each lap around the list is marked by one empty result.
        [[nodiscard]]
        constexpr auto try_next(
        ) noexcept
        -> std::optional<std::reference_wrapper<const value_type>> {
            auto current = this->try_value();
            ++*this;
            return current;
        }
    };
} // namespace containers::detail::intrusive_circular_list

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_CONST_ITERATOR_HPP
