#ifndef CONTAINERS_DETAIL_BINARY_SEARCH_TREE_NODE_BASE_HPP
#define CONTAINERS_DETAIL_BINARY_SEARCH_TREE_NODE_BASE_HPP

// ISO C++ Includes
#include <utility>

namespace containers::detail::binary_search_tree {
    // ── `struct node_base` Definition ───────────────────────────────────────
    // The links of a node. A tree also has one `node_base` with no value, its
    // sentinel, which is the end position. The sentinel is the only node in a
    // tree with no parent. Its `left` is the root and its `right` is the last
    // node, both null if the tree is empty.
    struct node_base {
        // ── Fields ──────────────────────────────────────────────────────────
        struct node_base* parent;

        struct node_base* left;

        struct node_base* right;

        // ── Constructors ────────────────────────────────────────────────────
        constexpr node_base() noexcept : parent(nullptr),
                                         left(nullptr),
                                         right(nullptr) {}

        constexpr node_base(
            struct node_base* const parent,
            struct node_base* const left,
            struct node_base* const right
        ) noexcept : parent(parent), left(left), right(right) {}

        constexpr node_base(const struct node_base&) noexcept = default;

        constexpr node_base(
            struct node_base&& other
        ) noexcept : parent(std::exchange(other.parent, nullptr)),
                     left(std::exchange(other.left, nullptr)),
                     right(std::exchange(other.right, nullptr)) {}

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
            return *this;
        }

        [[nodiscard]]
        friend constexpr auto operator==(
            const struct node_base&,
            const struct node_base&
        ) noexcept -> bool = default;

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto has_parent() const noexcept -> bool {
            return this->parent != nullptr;
        }

        [[nodiscard]]
        constexpr auto has_left() const noexcept -> bool {
            return this->left != nullptr;
        }

        [[nodiscard]]
        constexpr auto has_right() const noexcept -> bool {
            return this->right != nullptr;
        }

        // The first node of the subtree under this one.
        [[nodiscard]]
        constexpr auto min() noexcept -> struct node_base* {
            struct node_base* node = this;
            while (node->has_left()) {
                node = node->left;
            }
            return node;
        }

        // The last node of the subtree under this one.
        [[nodiscard]]
        constexpr auto max() noexcept -> struct node_base* {
            struct node_base* node = this;
            while (node->has_right()) {
                node = node->right;
            }
            return node;
        }

        // The node after this one in the tree's order, which is the sentinel
        // if this is the last. This must not be the sentinel itself.
        [[nodiscard]]
        constexpr auto next() noexcept -> struct node_base* {
            if (this->has_right()) {
                return this->right->min();
            }

            // The root is the sentinel's left child, so this stops there.
            struct node_base* node = this;
            while (node != node->parent->left) {
                node = node->parent;
            }
            return node->parent;
        }

        // The node before this one in the tree's order, or null if this is
        // the first.
        [[nodiscard]]
        constexpr auto prev() noexcept -> struct node_base* {
            if (!this->has_parent()) {
                return this->right;
            }

            if (this->has_left()) {
                return this->left->max();
            }

            struct node_base* node = this;
            while (node->has_parent() && node == node->parent->left) {
                node = node->parent;
            }
            return node->parent;
        }
    };
} // namespace containers::detail::binary_search_tree

#endif // #ifndef CONTAINERS_DETAIL_BINARY_SEARCH_TREE_NODE_BASE_HPP
