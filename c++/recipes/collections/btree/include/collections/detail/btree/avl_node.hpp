#ifndef COLLECTIONS_DETAIL_BTREE_AVL_NODE_HPP
#define COLLECTIONS_DETAIL_BTREE_AVL_NODE_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <utility>

// Local Includes
#include "collections/detail/btree/node_base.hpp"

namespace collections::detail::btree {
    // ── `struct avl_node` Definition ────────────────────────────────────────
    struct avl_node : public node_base {
        // ── Fields ──────────────────────────────────────────────────────────
        std::ptrdiff_t height;

        // ── Constructors ────────────────────────────────────────────────────
        constexpr avl_node() noexcept : height(-1) {}

        explicit constexpr avl_node(
            const std::ptrdiff_t height
        ) noexcept : height(height) {}
        
        constexpr avl_node(
            struct node_base* const parent,
            struct node_base* const left,
            struct node_base* const right
        ) noexcept : node_base(parent, left, right),
                     height(-1) {}

        constexpr avl_node(
            struct node_base* const parent,
            struct node_base* const left,
            struct node_base* const right,
            const std::ptrdiff_t height
        ) noexcept : node_base(parent, left, right), height(height) {}

        constexpr avl_node(const struct avl_node&) noexcept = default;

        constexpr avl_node(
            struct avl_node&& other
        ) noexcept : node_base(std::move(other)),
                     height(std::exchange(other.height, -1)) {}

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~avl_node() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const struct avl_node&
        ) noexcept -> struct avl_node& = default;

        constexpr auto operator=(
            struct avl_node&& other
        ) noexcept -> struct avl_node& {
            if (this == &other) [[unlikely]] {
                return *this;
            }
            
            this->parent = std::exchange(other.parent, nullptr);
            this->left = std::exchange(other.left, nullptr);
            this->right = std::exchange(other.right, nullptr);
            this->height = std::exchange(other.height, -1);
            return *this;
        }

        [[nodiscard]]
        friend constexpr auto operator==(
            const struct avl_node&,
            const struct avl_node&
        ) noexcept -> bool = default;

        // ── Static Methods ──────────────────────────────────────────────────

        
        
        // ── Methods ─────────────────────────────────────────────────────────
        

    
    };
} // namespace collections::detail::btree

#endif // #ifndef COLLECTIONS_DETAIL_BTREE_AVL_NODE_HPP
