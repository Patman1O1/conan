#ifndef CONTAINERS_DETAIL_INTRUSIVE_FORWARD_LIST_CONST_ITERATOR_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_FORWARD_LIST_CONST_ITERATOR_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <stdexcept>

// Local Includes
#include "containers/detail/intrusive_forward_list/iterator.hpp"
#include "containers/detail/intrusive_forward_list/node_access.hpp"

namespace containers {
    // ── `class intrusive_forward_list` Forward Declaration ──────────────────
    template<typename, typename>
    class intrusive_forward_list;
} // namespace containers

namespace containers::detail::intrusive_forward_list {
    // ── `class const_iterator` Definition ───────────────────────────────────
    template<typename T, typename Tag>
    class const_iterator {
    public:
        // ── Type Aliases (Public) ───────────────────────────────────────────
        using value_type = T;

        using difference_type = std::ptrdiff_t;

        using tag_type = Tag;

        using reference = const value_type&;

        using pointer = const value_type*;

        using iterator_category = std::forward_iterator_tag;

        using iterator_concept = std::forward_iterator_tag;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using access = node_access<value_type, tag_type>;

        using node_type = access::hook_type;

        // ── Friends ─────────────────────────────────────────────────────────
        friend class containers::intrusive_forward_list<value_type, tag_type>;

        // ── Fields ──────────────────────────────────────────────────────────
        // Not const, so the list can be modified at this position
        node_type* node_;

        // ── Constructor (Private) ───────────────────────────────────────────
        explicit constexpr const_iterator(
            node_type* const node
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
            if (this->node_ != nullptr) {
                this->node_ = this->node_->links_.next;
            }
            return *this;
        }

        constexpr auto operator++(int) noexcept -> const_iterator {
            const_iterator tmp = *this;
            ++*this;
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
        [[nodiscard]]
        constexpr auto has_value() const noexcept -> bool {
            return this->node_ != nullptr;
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
} // namespace containers::detail::intrusive_forward_list

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_FORWARD_LIST_CONST_ITERATOR_HPP
