#ifndef CONTAINERS_DETAIL_INTRUSIVE_LIST_CONST_ITERATOR_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_LIST_CONST_ITERATOR_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <stdexcept>

// Local Includes
#include "containers/detail/intrusive_list/iterator.hpp"
#include "containers/intrusive_list_hook.hpp"

namespace containers {
    // ── `class intrusive_list` Forward Declaration ──────────────────────────
    template<typename, typename>
    class intrusive_list;
} // namespace containers

namespace containers::detail::intrusive_list {
    // ── `class const_iterator` Definition ───────────────────────────────────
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
        using hook_type = intrusive_list_hook<Tag>;

        // ── Friends ─────────────────────────────────────────────────────────
        friend class containers::intrusive_list<T, Tag>;

        // ── Fields ──────────────────────────────────────────────────────────
        // Not const, so the list can be modified at this position
        hook_type* hook_;

        // ── Constructor (Private) ───────────────────────────────────────────
        explicit constexpr const_iterator(
            hook_type* const hook
        ) noexcept : hook_(hook) {}

    public:
        // ── Constructors (Public) ───────────────────────────────────────────
        constexpr const_iterator() noexcept : hook_(nullptr) {}

        // Intentionally implicit: iterator -> const_iterator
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
                this->hook_ = this->hook_->links_.next;
            }
            return *this;
        }

        constexpr auto operator++(int) noexcept -> const_iterator {
            const_iterator tmp = *this;
            ++*this;
            return tmp;
        }

        constexpr auto operator--() noexcept -> const_iterator& {
            if (
                this->hook_ != nullptr &&
                this->hook_->links_.prev != nullptr
            ) {
                this->hook_ = this->hook_->links_.prev;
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
        // Whether this refers to an element. Only the end of a list has a hook
        // with nothing after it.
        [[nodiscard]]
        constexpr auto has_value() const noexcept -> bool {
            return this->hook_ != nullptr &&
                this->hook_->links_.next != nullptr;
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
} // namespace containers::detail::intrusive_list

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_LIST_CONST_ITERATOR_HPP
