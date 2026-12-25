#ifndef COLLECTIONS_DETAIL_FORWARD_LIST_ITERATOR_HPP
#define COLLECTIONS_DETAIL_FORWARD_LIST_ITERATOR_HPP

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
#include "collections/detail/forward_list/node.hpp"
#include "collections/detail/forward_list/node_base.hpp"

namespace collections {
    // ── `class forward_list` Forward Declaration ────────────────────────────
    template<typename, typename>
    class forward_list;
} // namespace collections

namespace collections::detail::forward_list {
    // ── `class const_iterator` Forward Declaration ──────────────────────────
    template<typename, typename>
    class const_iterator;

    // ── `class iterator` Definition ─────────────────────────────────────────
    template<typename T, typename Allocator = std::allocator<T>>
    class iterator {
    public:
        // ── Type Aliases (Public) ───────────────────────────────────────────
        using value_type = T;

        using difference_type = std::ptrdiff_t;

        using allocator_type = Allocator;

        using ator_traits = std::allocator_traits<allocator_type>;

        using reference = value_type&;

        using pointer = ator_traits::pointer;

        using iterator_category = std::forward_iterator_tag;

        using iterator_concept = std::forward_iterator_tag;

    private:
        // ── Friends ─────────────────────────────────────────────────────────
        friend class collections::forward_list<value_type, allocator_type>;

        friend class const_iterator<value_type, allocator_type>;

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

        constexpr auto operator++() noexcept -> iterator& {
            if (this->node_ == nullptr) {
                return *this;
            }

            this->node_ = this->node_->next;

            return *this;
        }

        constexpr auto operator++(int) noexcept -> iterator {
            iterator tmp = *this;
            ++*this;
            return tmp;
        }

        [[nodiscard]]
        constexpr auto operator*() const noexcept -> reference {
            return static_cast<node<value_type>*>(this->node_)->value;
        }

        [[nodiscard]]
        constexpr auto operator->() const noexcept -> pointer {
            return std::pointer_traits<pointer>::pointer_to(**this);
        }

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto has_value() const noexcept -> bool {
            return this->node_ != nullptr;
        }

        [[nodiscard]]
        constexpr auto value() const -> reference {
            if (!this->has_value()) {
                throw std::runtime_error("cannot deference nullptr");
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
} // namespace collections::detail::forward_list

#endif // #ifndef COLLECTIONS_DETAIL_FORWARD_LIST_ITERATOR_HPP
