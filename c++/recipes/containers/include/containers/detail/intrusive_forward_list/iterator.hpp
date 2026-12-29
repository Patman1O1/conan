#ifndef CONTAINERS_DETAIL_INTRUSIVE_FORWARD_LIST_ITERATOR_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_FORWARD_LIST_ITERATOR_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <stdexcept>

// Local Includes
#include "containers/detail/intrusive_forward_list/node_access.hpp"

namespace containers {
    // ── `class intrusive_forward_list` Forward Declaration ──────────────────
    template<typename, typename>
    class intrusive_forward_list;
} // namespace containers

namespace containers::detail::intrusive_forward_list {
    // ── `class const_iterator` Forward Declaration ──────────────────────────
    template<typename, typename>
    class const_iterator;

    // ── `class iterator` Definition ─────────────────────────────────────────
    template<typename T, typename Tag>
    class iterator {
    public:
        // ── Type Aliases (Public) ───────────────────────────────────────────
        using value_type = T;

        using difference_type = std::ptrdiff_t;

        using tag_type = Tag;

        using reference = value_type&;

        using pointer = value_type*;

        using iterator_category = std::forward_iterator_tag;

        using iterator_concept = std::forward_iterator_tag;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using access = node_access<value_type, tag_type>;

        using node_type = access::hook_type;

        // ── Friends ─────────────────────────────────────────────────────────
        friend class containers::intrusive_forward_list<value_type, tag_type>;

        friend class const_iterator<value_type, tag_type>;

        // ── Fields ──────────────────────────────────────────────────────────
        node_type* node_;

        // ── Constructor (Private) ───────────────────────────────────────────
        explicit constexpr iterator(
            node_type* const node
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

            this->node_ = this->node_->links_.next;

            return *this;
        }

        constexpr auto operator++(int) noexcept -> iterator {
            iterator tmp = *this;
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
} // namespace containers::detail::intrusive_forward_list

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_FORWARD_LIST_ITERATOR_HPP
