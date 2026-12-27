#ifndef CONTAINERS_DETAIL_AVL_TREE_NODE_BASE_HPP
#define CONTAINERS_DETAIL_AVL_TREE_NODE_BASE_HPP

// ISO C++ Includes
#include <algorithm>
#include <utility>

namespace containers::detail::avl_tree {
    // ── `struct node_base` Definition ───────────────────────────────────────
    // The links of a node. A tree also has one `node_base` with no value, its
    // sentinel, which is the end position. The sentinel is the only node in a
    // tree with no parent. Its `left` is the root and its `right` is the last
    // node, both null if the tree is empty.
    //
    // Each node also has the height of its subtree. A tree keeps the heights
    // of any node's two subtrees within one of each other, which keeps the
    // whole tree short.
    struct node_base {
        // ── Fields ──────────────────────────────────────────────────────────
        struct node_base* parent;

        struct node_base* left;

        struct node_base* right;

        // The most nodes on any path down from this one, counting this one.
        // Unused in the sentinel. An `int` is plenty, because the height only
        // grows with the logarithm of the size.
        int height;

        // ── Constructors ────────────────────────────────────────────────────
        constexpr node_base() noexcept : parent(nullptr),
                                         left(nullptr),
                                         right(nullptr),
                                         height(1) {}

        constexpr node_base(
            struct node_base* const parent,
            struct node_base* const left,
            struct node_base* const right,
            const int height = 1
        ) noexcept : parent(parent),
                     left(left),
                     right(right),
                     height(height) {}

        constexpr node_base(const struct node_base&) noexcept = default;

        constexpr node_base(
            struct node_base&& other
        ) noexcept : parent(std::exchange(other.parent, nullptr)),
                     left(std::exchange(other.left, nullptr)),
                     right(std::exchange(other.right, nullptr)),
                     height(std::exchange(other.height, 1)) {}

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
            this->height = std::exchange(other.height, 1);
            return *this;
        }

        [[nodiscard]]
        friend constexpr auto operator==(
            const struct node_base&,
            const struct node_base&
        ) noexcept -> bool = default;

        // ── Static Methods ──────────────────────────────────────────────────
        // The height of the subtree under `node`, which may be null.
        [[nodiscard]]
        static constexpr auto height_of(
            const struct node_base* const node
        ) noexcept -> int {
            return node == nullptr ? 0 : node->height;
        }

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

        // How much taller the left subtree is than the right. It is negative
        // if the right one is taller.
        [[nodiscard]]
        constexpr auto balance() const noexcept -> int {
            return height_of(this->left) - height_of(this->right);
        }

        // Works out this node's height from its children's.
        constexpr void update_height() noexcept {
            this->height =
                std::max(height_of(this->left), height_of(this->right)) + 1;
        }

        // Puts the subtree `with`, which may be null, in the place of this
        // one. This must have a parent, which may be the sentinel.
        constexpr void replace_with(struct node_base* const with) noexcept {
            // The sentinel's right isn't a child, but the root is also its
            // left, which is checked first.
            if (this == this->parent->left) {
                this->parent->left = with;
            } else {
                this->parent->right = with;
            }

            if (with != nullptr) {
                with->parent = this->parent;
            }
        }

        // Moves the right child, which must exist, up into this node's place,
        // and this node down to its left. The order stays the same. Returns
        // the node now on top.
        constexpr auto rotate_left() noexcept -> struct node_base* {
            struct node_base* const top = this->right;
            this->replace_with(top);

            this->right = top->left;
            if (this->has_right()) {
                this->right->parent = this;
            }
            top->left = this;
            this->parent = top;

            this->update_height();
            top->update_height();
            return top;
        }

        // The mirror image of `rotate_left`.
        constexpr auto rotate_right() noexcept -> struct node_base* {
            struct node_base* const top = this->left;
            this->replace_with(top);

            this->left = top->right;
            if (this->has_left()) {
                this->left->parent = this;
            }
            top->right = this;
            this->parent = top;

            this->update_height();
            top->update_height();
            return top;
        }

        // Corrects this node's height, and rotates if one of its subtrees is
        // two taller than the other. Both subtrees must already be balanced.
        // Returns the node now on top.
        constexpr auto rebalance() noexcept -> struct node_base* {
            const int balance = this->balance();
            if (balance > 1) {
                // If the left child's right subtree is the tall one, one
                // rotation would only move it across, so shorten it first.
                if (this->left->balance() < 0) {
                    this->left->rotate_left();
                }
                return this->rotate_right();
            }

            if (balance < -1) {
                if (this->right->balance() > 0) {
                    this->right->rotate_right();
                }
                return this->rotate_left();
            }

            this->update_height();
            return this;
        }
    };
} // namespace containers::detail::avl_tree

#endif // #ifndef CONTAINERS_DETAIL_AVL_TREE_NODE_BASE_HPP
