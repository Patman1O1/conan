#ifndef COLLECTIONS_DETAIL_BTREE_NODE_HANDLE_HPP
#define COLLECTIONS_DETAIL_BTREE_NODE_HANDLE_HPP

// ISO C Includes

// ISO C++ Includes
#include <memory>
#include <optional>
#include <utility>

// Local Includes
#include "collections/detail/btree/node.hpp"

namespace collections {
    // ── Forward Declarations ────────────────────────────────────────────────
    template<typename T, typename Compare, typename Allocator>
    class btree;
} // namespace collections

namespace collections::detail::btree {
    // ── `struct node_handle` Definition ─────────────────────────────────────
    // A node taken out of a tree with `extract()`, along with the allocator
    // that made it. It can be put back with `insert()`, into the same tree or
    // another one with the same element and allocator types, whatever its
    // comparator.
    template<typename T, typename Allocator>
    struct node_handle {
    public:
        // ── Type Aliases (Public) ───────────────────────────────────────────
        using value_type = T;

        using allocator_type = Allocator;

        using reference = value_type&;

        using container_node_type = struct node<value_type>;

        using pointer = container_node_type*;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using node_allocator_type = std::allocator_traits<
            allocator_type
        >::template rebind_alloc<container_node_type>;

        using node_ator_traits = std::allocator_traits<node_allocator_type>;

        // ── Friends ─────────────────────────────────────────────────────────
        template<typename, typename, typename>
        friend class ::collections::btree;

        // ── Fields ──────────────────────────────────────────────────────────
        pointer ptr;

        std::optional<node_allocator_type> alloc;

        // ── Constructors (Private) ──────────────────────────────────────────
        // Takes ownership of `ptr`, a node already unlinked from a tree, along
        // with the allocator that made it.
        constexpr node_handle(
            const pointer ptr,
            const node_allocator_type& alloc
        ) noexcept : ptr(ptr), alloc(alloc) {}

        // ── Methods (Private) ───────────────────────────────────────────────
        // Gives up ownership of the node without destroying it, leaving the
        // handle empty. Used when a tree takes the node over.
        [[nodiscard]]
        constexpr auto release() noexcept -> pointer {
            this->alloc.reset();
            return std::exchange(this->ptr, nullptr);
        }

        constexpr void destroy() noexcept {
            if (this->ptr != nullptr) {
                node_ator_traits::destroy(*this->alloc, this->ptr);
                node_ator_traits::deallocate(*this->alloc, this->ptr, 1);
                this->ptr = nullptr;
            }
            this->alloc.reset();
        }

    public:
        // ── Constructors (Public) ───────────────────────────────────────────
        constexpr node_handle() noexcept : ptr(nullptr), alloc() {}

        node_handle(const struct node_handle&) = delete;

        constexpr node_handle(
            struct node_handle&& other
        ) noexcept : ptr(std::exchange(other.ptr, nullptr)),
                     alloc(std::move(other.alloc)) {
            other.alloc.reset();
        }

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~node_handle() noexcept { this->destroy(); }

        // ── Operators ───────────────────────────────────────────────────────
        auto operator=(
            const struct node_handle&
        ) -> struct node_handle& = delete;

        constexpr auto operator=(
            struct node_handle&& rhs
        ) noexcept -> struct node_handle& {
            if (this == std::addressof(rhs)) [[unlikely]] {
                return *this;
            }

            // `destroy()` leaves the allocator empty, so the incoming one is
            // always taken, as `std::set`'s node handles do.
            this->destroy();
            this->ptr = std::exchange(rhs.ptr, nullptr);
            this->alloc = std::move(rhs.alloc);
            rhs.alloc.reset();

            return *this;
        }

        [[nodiscard]]
        constexpr auto operator==(
            const struct node_handle& rhs
        ) const noexcept -> bool { return this->ptr == rhs.ptr; }

        // Only a handle holding a node may be dereferenced.
        [[nodiscard]]
        constexpr auto operator*() const noexcept -> reference {
            return this->ptr->value;
        }

        [[nodiscard]]
        explicit constexpr operator bool() const noexcept {
            return this->ptr != nullptr;
        }

        // ── Methods (Public) ────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto empty() const noexcept -> bool {
            return this->ptr == nullptr;
        }

        // Only a handle holding a node has a value.
        [[nodiscard]]
        constexpr auto value() const noexcept -> reference {
            return this->ptr->value;
        }

        // Only a handle holding a node has an allocator.
        [[nodiscard]]
        constexpr auto get_allocator() const noexcept -> allocator_type {
            return allocator_type(*this->alloc);
        }

        constexpr void swap(struct node_handle& other) noexcept(
            node_ator_traits::propagate_on_container_swap::value ||
            node_ator_traits::is_always_equal::value
        ) {
            using std::swap;
            swap(this->ptr, other.ptr);

            // An allocator that doesn't propagate stays put, unless one of the
            // handles has none to keep.
            if (
                !this->alloc.has_value() ||
                !other.alloc.has_value() ||
                node_ator_traits::propagate_on_container_swap::value
            ) {
                swap(this->alloc, other.alloc);
            }
        }

        // ── Friend Functions ────────────────────────────────────────────────
        friend constexpr void swap(
            struct node_handle& lhs,
            struct node_handle& rhs
        ) noexcept(noexcept(lhs.swap(rhs))) {
            lhs.swap(rhs);
        }
    };
} // namespace collections::detail::btree

#endif // #ifndef COLLECTIONS_DETAIL_BTREE_NODE_HANDLE_HPP
