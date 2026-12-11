#ifndef COLLECTIONS_DETAIL_BTREE_NODE_BASE_HPP
#define COLLECTIONS_DETAIL_BTREE_NODE_BASE_HPP

// ISO C++ Includes
#include <compare>

namespace collections::detail::btree {
    // ── Forward Declarations (Public) ───────────────────────────────────────
    struct node_base {
        // ── Fields ──────────────────────────────────────────────────────────
        struct node_base* parent;

        struct node_base* left;

        struct node_base* right;
        
        constexpr node_base() noexcept : parent(nullptr),
                                         left(nullptr),
                                         right(nullptr) {}

        constexpr node_base(
            struct node_base* const parent,
            struct node_base* const left,
            struct node_base* const right
        ) noexcept : parent(parent), left(left), right(right) {}

        constexpr ~node_base() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto operator==(
            const struct node_base&
        ) const noexcept -> bool = default;

        [[nodiscard]]
        constexpr auto operator<=>(
            const struct node_base&
        ) const noexcept -> std::strong_ordering = default;

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto is_root() const noexcept -> bool {
            return this->parent == nullptr;
        }

        [[nodiscard]]
        constexpr auto has_left() const noexcept -> bool {
            return this->left == nullptr;
        }

        [[nodiscard]]
        constexpr auto has_right() const noexcept -> bool {
            return this->right == nullptr;
        }
    };
} // namespace collections::detail::btree

#endif // #ifndef COLLECTIONS_DETAIL_BTREE_NODE_BASE_HPP
