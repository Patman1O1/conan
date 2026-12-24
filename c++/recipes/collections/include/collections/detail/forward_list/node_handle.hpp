#ifndef COLLECTIONS_DETAIL_FORWARD_LIST_NODE_HANDLE_HPP
#define COLLECTIONS_DETAIL_FORWARD_LIST_NODE_HANDLE_HPP

// ISO C++ Includes
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>

// Local Includes
#include "collections/detail/forward_list/node.hpp"

namespace collections {
    template<typename, typename>
    class forward_list;
} // namespace collections

namespace collections::detail::forward_list {
    // ── `struct node_handle` Definition ─────────────────────────────────────
    template<typename T, typename Allocator = std::allocator<T>>
    class node_handle {
    public:
        // ── Type Aliases (Public) ───────────────────────────────────────────
        using value_type = T;

        using allocator_type = Allocator;

        using reference = value_type&;

        using ator_traits = std::allocator_traits<allocator_type>;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using container_node_type = struct node<value_type>;

        using node_allocator_type =
            ator_traits::template rebind_alloc<container_node_type>;

        using node_ator_traits = std::allocator_traits<node_allocator_type>;

        using container_node_pointer = node_ator_traits::pointer;

        // ── Friends ─────────────────────────────────────────────────────────
        friend class collections::forward_list<value_type, allocator_type>;

        // ── Fields ──────────────────────────────────────────────────────────
        container_node_pointer node_;

        [[no_unique_address]]
        std::optional<allocator_type> alloc_;

        // ── Constructors (Private) ──────────────────────────────────────────
        explicit constexpr node_handle(
            container_node_pointer const node,
            const allocator_type& alloc
        ) noexcept : node_(node), alloc_(alloc) {}

        // ── Methods (Private) ───────────────────────────────────────────────
        constexpr void destroy_node() noexcept {
            if (this->empty()) {
                return;
            }

            node_allocator_type alloc(this->alloc_.value());
            node_ator_traits::destroy(alloc, std::to_address(this->node_));
            node_ator_traits::deallocate(alloc, this->node_, 1);
        }
    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr node_handle() noexcept : node_(nullptr),
                                           alloc_(std::nullopt) {}

        constexpr node_handle(const node_handle&) noexcept = delete;

        constexpr node_handle(
             node_handle&& other
        ) noexcept
        : node_(std::exchange(other.node_, nullptr)),
          alloc_(std::exchange(other.alloc_, std::nullopt)) {}

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~node_handle() noexcept { this->destroy_node(); }

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const node_handle&
        ) noexcept -> node_handle& = delete;

        constexpr auto operator=(
            node_handle&& other
        ) noexcept -> node_handle& {
            if (this == &other) [[unlikely]] {
                return *this;
            }

            this->destroy_node();
            this->node_ = std::exchange(other.node_, nullptr);
            if (other.alloc_.has_value()) {
                this->alloc_.emplace(std::move(other.alloc_.value()));
                other.alloc_.reset();
            }

            return *this;
        }

        [[nodiscard]]
        constexpr auto operator==(
            const node_handle& other
        ) const noexcept(
            noexcept(
                this->node_ == other.node_ && this->alloc_ == other.alloc_
            )
        ) -> bool = default;

        [[nodiscard]]
        explicit constexpr operator bool() const noexcept {
            return !this->empty();
        }

        // ── Methods (Public) ────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto empty() const noexcept -> bool {
            return this->node_ == nullptr;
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

            return this->node_->value;
        }

        [[nodiscard]]
        constexpr auto value() const -> reference {
            if (this->empty()) {
                throw std::runtime_error(
                    "Cannot access an empty node's value."
                );
            }
            return this->node_->value;
        }

        constexpr void swap(node_handle& other) noexcept {
            using std::swap;

            if (this->alloc_.has_value() && other.alloc_.has_value()) {
                if constexpr (ator_traits::propagate_on_container_swap::value) {
                    swap(this->alloc_.value(), other.alloc_.value());
                }
            } else if (this->alloc_.has_value()) {
                other.alloc_.emplace(std::move(this->alloc_.value()));
                this->alloc_.reset();
            } else if (other.alloc_.has_value()) {
                this->alloc_.emplace(std::move(other.alloc_.value()));
                other.alloc_.reset();
            }

            swap(this->node_, other.node_);
        }

        friend constexpr void swap(
            node_handle& lhs,
            node_handle& rhs
        ) noexcept { lhs.swap(rhs); }
    };
} // namespace collections::detail::forward_list

#endif // #ifndef COLLECTIONS_DETAIL_FORWARD_LIST_NODE_HANDLE_HPP
