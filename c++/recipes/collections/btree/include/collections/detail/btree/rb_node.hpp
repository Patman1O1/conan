#ifndef COLLECTIONS_DETAIL_BTREE_RB_NODE_HPP
#define COLLECTIONS_DETAIL_BTREE_RB_NODE_HPP

// ISO C++ Includes
#include <utility>

// Local Includes
#include "collections/detail/btree/color.hpp"
#include "collections/detail/btree/node_base.hpp"

namespace collections::detail::btree {
    // ── `struct rb_node` Definition ─────────────────────────────────────────
    struct rb_node : public node_base {
        // ── Fields ──────────────────────────────────────────────────────────
        enum color color;

        // ── Constructors ────────────────────────────────────────────────────
        constexpr rb_node() noexcept : color(color::black) {}

        explicit constexpr rb_node(
            const enum color color
        ) noexcept : color(color) {}
        
        constexpr rb_node(
            struct node_base* const parent,
            struct node_base* const left,
            struct node_base* const right
        ) noexcept : node_base(parent, left, right),
                     color(color::black) {}

        constexpr rb_node(
            struct node_base* const parent,
            struct node_base* const left,
            struct node_base* const right,
            const enum color color
        ) noexcept : node_base(parent, left, right), color(color) {}

        constexpr rb_node(const struct rb_node&) noexcept = default;

        constexpr rb_node(
            struct rb_node&& other
        ) noexcept : node_base(std::move(other)),
                     color(std::exchange(other.color, color::black)) {}

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~rb_node() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const struct rb_node&
        ) noexcept -> struct rb_node& = default;

        constexpr auto operator=(
            struct rb_node&& other
        ) noexcept -> struct rb_node& {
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
            const struct rb_node&,
            const struct rb_node&
        ) noexcept -> bool = default;

        // ── Static Methods ──────────────────────────────────────────────────

        
        
        // ── Methods ─────────────────────────────────────────────────────────
        

    
    };
} // namespace collections::detail::btree

#endif // #ifndef COLLECTIONS_DETAIL_BTREE_RB_NODE_HPP
