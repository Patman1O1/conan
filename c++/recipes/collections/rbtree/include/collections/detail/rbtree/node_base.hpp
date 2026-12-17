#ifndef COLLECTIONS_DETAIL_RBTREE_NODE_BASE_HPP
#define COLLECTIONS_DETAIL_RBTREE_NODE_BASE_HPP

// ISO C Includes

// ISO C++ Includes
#include <utility>

// Btree Includes
#include "collections/detail/btree/node_base.hpp"

// Local Includes
#include "collections/detail/rbtree/color.hpp"

namespace collections::detail::rbtree {
    // ── `struct node_base` Definition ───────────────────────────────────────
    struct node_base : public btree::node_base  {
        // ── Fields ──────────────────────────────────────────────────────────
        enum color color; 

        // ── Constructors ────────────────────────────────────────────────────
        constexpr node_base() noexcept : btree::node_base() {
            this->color = color::black;
        }

        constexpr node_base(
            const enum color color
        ) noexcept : btree::node_base() {
            this->color = color;
        }
        
        constexpr node_base(
            const enum color color,
            struct node_base* const parent,
            struct node_base* const left,
            struct node_base* const right
        ) noexcept : btree::node_base(parent, left, right) {
            this->color = color;
        }

        constexpr node_base(const struct node_base&) noexcept = default;

        constexpr node_base(
            struct node_base&& other
        ) noexcept : btree::node_base(std::move(other)) {
            this->color = std::exchange(other.color, color::black);
        }

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~node_base() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const struct node_base&
        ) noexcept -> struct node_base& = default;

        constexpr auto operator=(
            struct node_base&& other
        ) noexcept -> struct node_base& {
            if (this == &other) [[unlikely]] {
                return *this;
            }
            
            this->parent = std::exchange(other.parent, nullptr);
            this->left = std::exchange(other.left, nullptr);
            this->right = std::exchange(other.right, nullptr);
            this->color = std::exchange(other.color, color::black);
            return *this;
        }

        [[nodiscard]]
        friend constexpr auto operator==(
            const struct node_base&,
            const struct node_base&
        ) noexcept -> bool = default;

        // ── Static Methods ──────────────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto root(
            struct node_base* node
        ) noexcept -> struct node_base* {
            return btree::node_base::root(node);
        }

        [[nodiscard]]
        static constexpr auto leftmost(
            struct node_base* node
        ) noexcept -> struct node_base* {
            return btree::node_base::leftmost(node);
        }

        [[nodiscard]]
        static constexpr auto rightmost(
            struct node_base* node
        ) noexcept -> struct node_base* {
            return btree::node_base::rightmost(node);
        }

        [[nodiscard]]
        static constexpr auto inorder_successor(
           const struct node_base* node
        ) noexcept -> struct node_base* {
            return btree::node_base::inorder_successor(node);
        }
        
        [[nodiscard]]
        static constexpr auto inorder_predecessor(
            const struct node_base* node
        ) noexcept -> struct node_base* {
            return btree::node_base::inorder_predecessor(node);
        }
        
        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto is_red() const noexcept -> bool {
            return this->color == color::red;
        }

        [[nodiscard]]
        constexpr auto is_black() const noexcept -> bool {
            return this->color == color::black;
        }
    };
} // namespace collections::detail::rbtree

#endif // #ifndef COLLECTIONS_DETAIL_RBTREE_NODE_BASE_HPP
