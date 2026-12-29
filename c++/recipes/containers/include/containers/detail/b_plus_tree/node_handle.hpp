#ifndef CONTAINERS_DETAIL_B_PLUS_TREE_NODE_HANDLE_HPP
#define CONTAINERS_DETAIL_B_PLUS_TREE_NODE_HANDLE_HPP

// ISO C++ Includes
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>

// Local Includes
#include "containers/detail/b_plus_tree/slot.hpp"

namespace containers {
    // ── `class b_plus_tree` Forward Declaration ─────────────────────────────
    template<typename, typename, typename>
    class b_plus_tree;
} // namespace containers

namespace containers::detail::b_plus_tree {
    // ── `class node_handle` Definition ──────────────────────────────────────
    // Owns an element taken out of a tree, so it can be changed or moved to
    // another tree without copying it.
    //
    // A tree's nodes each hold many elements, so this holds the element
    // itself, and not a node. Moving a handle moves its element.
    template<typename T, typename Allocator = std::allocator<T>>
    class node_handle {
    public:
        // ── Type Aliases (Public) ───────────────────────────────────────────
        using value_type = T;

        using allocator_type = Allocator;

        using reference = value_type&;

        using ator_traits = std::allocator_traits<allocator_type>;

    private:
        // ── Friends ─────────────────────────────────────────────────────────
        template<typename, typename, typename>
        friend class containers::b_plus_tree;

        // ── Fields ──────────────────────────────────────────────────────────
        // Mutable because a const handle still lets its element be changed.
        mutable union slot<value_type> slot_;

        // Has a value exactly when `slot_` does.
        std::optional<allocator_type> alloc_;

        // ── Constructors (Private) ──────────────────────────────────────────
        template<typename... Args>
        explicit constexpr node_handle(
            const allocator_type& alloc,
            const std::in_place_t,
            Args&&... args
        ) : alloc_(alloc) {
            ator_traits::construct(
                *this->alloc_,
                std::addressof(this->slot_.value),
                std::forward<Args>(args)...
            );
        }

        // ── Methods (Private) ───────────────────────────────────────────────
        constexpr void reset() noexcept {
            if (!this->empty()) {
                ator_traits::destroy(
                    *this->alloc_,
                    std::addressof(this->slot_.value)
                );
                this->alloc_.reset();
            }
        }

        // Takes the element of `other`, if it has one. This must be empty.
        constexpr void take(node_handle& other) noexcept {
            if (!other.empty()) {
                // The allocator goes with the element it must destroy.
                // Emplacing it needs no assignment, which allocators may not
                // have.
                this->alloc_.emplace(*other.alloc_);
                ator_traits::construct(
                    *this->alloc_,
                    std::addressof(this->slot_.value),
                    std::move(other.slot_.value)
                );
                other.reset();
            }
        }

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr node_handle() noexcept : alloc_(std::nullopt) {}

        constexpr node_handle(const node_handle&) = delete;

        constexpr node_handle(node_handle&& other) noexcept : node_handle() {
            this->take(other);
        }

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~node_handle() noexcept { this->reset(); }

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(const node_handle&) -> node_handle& = delete;

        constexpr auto operator=(
            node_handle&& other
        ) noexcept -> node_handle& {
            if (this == &other) [[unlikely]] {
                return *this;
            }

            this->reset();
            this->take(other);
            return *this;
        }

        [[nodiscard]]
        explicit constexpr operator bool() const noexcept {
            return !this->empty();
        }

        // ── Methods (Public) ────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto empty() const noexcept -> bool {
            return !this->alloc_.has_value();
        }

        [[nodiscard]]
        constexpr auto try_get_allocator(
        ) const noexcept -> std::optional<allocator_type> {
            return this->alloc_;
        }

        [[nodiscard]]
        constexpr auto get_allocator() const -> allocator_type {
            return this->alloc_.value();
        }

        [[nodiscard]]
        constexpr auto try_value(
        ) const noexcept -> std::optional<std::reference_wrapper<value_type>> {
            if (this->empty()) {
                return std::nullopt;
            }

            return this->slot_.value;
        }

        [[nodiscard]]
        constexpr auto value() const -> reference {
            if (this->empty()) {
                throw std::runtime_error(
                    "Cannot access an empty node's value."
                );
            }
            return this->slot_.value;
        }

        constexpr void swap(node_handle& other) noexcept {
            node_handle old = std::move(*this);
            *this = std::move(other);
            other = std::move(old);
        }

        friend constexpr void swap(
            node_handle& lhs,
            node_handle& rhs
        ) noexcept { lhs.swap(rhs); }
    };
} // namespace containers::detail::b_plus_tree

#endif // #ifndef CONTAINERS_DETAIL_B_PLUS_TREE_NODE_HANDLE_HPP
