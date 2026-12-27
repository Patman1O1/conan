#ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_ITERATOR_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_ITERATOR_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <functional>
#include <iterator>
#include <optional>
#include <memory>
#include <stdexcept>
#include <utility>

// Local Includes
#include "containers/detail/intrusive_circular_list/hook_traits.hpp"
#include "containers/detail/intrusive_circular_list/node_base.hpp"
#include "containers/detail/intrusive_circular_list/sentinel.hpp"

namespace containers {
    // ── `class intrusive_circular_list` Forward Declaration ─────────────────
    template<typename, typename>
    class intrusive_circular_list;
} // namespace containers

namespace containers::detail::intrusive_circular_list {
    // ── `class const_iterator` Forward Declaration ──────────────────────────
    template<typename, typename>
    class const_iterator;

    // ── `class iterator` Definition ─────────────────────────────────────────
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
        // ── Friends ─────────────────────────────────────────────────────────
        friend class containers::intrusive_circular_list<value_type, tag_type>;

        friend class const_iterator<value_type, tag_type>;

        // ── Fields ──────────────────────────────────────────────────────────
        node_base* node_;

        // ── Constructor (Private) ───────────────────────────────────────────
        explicit constexpr iterator(
            node_base* const node
        ) noexcept : node_(node) {}

    public:
        // ── Constructor (Public) ────────────────────────────────────────────
        constexpr iterator() noexcept : node_(nullptr) {}

        constexpr iterator(const iterator&) noexcept = default;

        constexpr iterator(iterator&&) noexcept = default;

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~iterator() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const iterator&
        ) noexcept -> iterator& = default;

        constexpr auto operator=(iterator&&) noexcept -> iterator& = default;

        [[nodiscard]]
        constexpr auto operator==(
            const iterator&
        ) const noexcept -> bool = default;

        // Goes around: incrementing the end gives the first element, or the
        // end again if the list is empty.
        constexpr auto operator++() noexcept -> iterator& {
            if (this->node_ != nullptr) {
                this->node_ = next_around(this->node_);
            }
            return *this;
        }

        constexpr auto operator++(int) noexcept -> iterator {
            iterator tmp = *this;
            ++*this;
            return tmp;
        }

        // Goes around too: decrementing the first element gives the end, and
        // decrementing the end gives the last element.
        constexpr auto operator--() noexcept -> iterator& {
            if (this->node_ != nullptr && this->node_->links_.has_prev()) {
                this->node_ = this->node_->links_.prev;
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
        ) const noexcept -> std::optional<std::reference_wrapper<value_type>> {
            if (!this->has_value()) {
                return std::nullopt;
            }

            return **this;
        }

        [[nodiscard]]
        constexpr auto next() -> reference {
            reference value = this->value();
            ++*this;
            return value;
        }

        // At the end, returns nothing and moves on to the first element, so
        // each lap around the list is marked by one empty result.
        [[nodiscard]]
        constexpr auto try_next(
        ) noexcept -> std::optional<std::reference_wrapper<value_type>> {
            auto value = this->try_value();
            ++*this;
            return value;
        }
    };
} // namespace containers::detail::intrusive_circular_list

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_ITERATOR_HPP
