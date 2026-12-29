#ifndef CONTAINERS_DETAIL_INTRUSIVE_LIST_ITERATOR_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_LIST_ITERATOR_HPP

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
#include "containers/intrusive_list_hook.hpp"

namespace containers {
    // ── `class intrusive_list` Forward Declaration ──────────────────────────
    template<typename, typename>
    class intrusive_list;
} // namespace containers

namespace containers::detail::intrusive_list {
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

        using reference = value_type&;

        using pointer = value_type*;

        using iterator_category = std::bidirectional_iterator_tag;

        using iterator_concept = std::bidirectional_iterator_tag;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using hook_type = intrusive_list_hook<Tag>;

        // ── Friends ─────────────────────────────────────────────────────────
        friend class containers::intrusive_list<T, Tag>;

        friend class const_iterator<T, Tag>;

        // ── Fields ──────────────────────────────────────────────────────────
        hook_type* hook_;

        // ── Constructor (Private) ───────────────────────────────────────────
        explicit constexpr iterator(
            hook_type* const hook
        ) noexcept : hook_(hook) {}

    public:
        // ── Constructor (Public) ────────────────────────────────────────────
        constexpr iterator() noexcept : hook_(nullptr) {}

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

        constexpr auto operator++() noexcept -> iterator& {
            if (this->has_value()) {
                this->hook_ = this->hook_->links_.next;
            }
            return *this;
        }

        constexpr auto operator++(int) noexcept -> iterator {
            iterator tmp = *this;
            ++*this;
            return tmp;
        }

        constexpr auto operator--() noexcept -> iterator& {
            if (
                this->hook_ != nullptr &&
                this->hook_->links_.prev != nullptr
            ) {
                this->hook_ = this->hook_->links_.prev;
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

        [[nodiscard]]
        constexpr auto try_next(
        ) noexcept -> std::optional<std::reference_wrapper<value_type>> {
            auto value = this->try_value();
            ++*this;
            return value;
        }
    };
} // namespace containers::detail::intrusive_list

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_LIST_ITERATOR_HPP
