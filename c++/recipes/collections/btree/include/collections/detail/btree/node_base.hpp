#ifndef COLLECTIONS_DETAIL_BTREE_NODE_BASE_HPP
#define COLLECTIONS_DETAIL_BTREE_NODE_BASE_HPP

// ISO C Includes

// ISO C++ Includes

// Local Includes

namespace collections::detail::btree {
    // ── `struct node_base` Definition ───────────────────────────────────────
    struct node_base  {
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

        // TODO: Need to test
        [[nodiscard]]
        friend constexpr auto operator==(
            const struct node_base&,
            const struct node_base&
        ) noexcept -> bool = default;

        // ── Static Methods ──────────────────────────────────────────────────
        // TODO: Need to test
        [[nodiscard]]
        static constexpr auto root(
            struct node_base* node
        ) noexcept -> struct node_base* {
            while (!node->is_root()) {
                node = node->parent;
            }
            return node;
        }

        // TODO: Need to test
        [[nodiscard]]
        static constexpr auto leftmost(
            struct node_base* node
        ) noexcept -> struct node_base* {
            while(node->has_left()) {
                node = node->left;
            }
            return node;
        }

        // TODO: Need to test
        [[nodiscard]]
        static constexpr auto rightmost(
            struct node_base* node
        ) noexcept -> struct node_base* {
            while(node->has_right()) {
                node = node->right;
            }
            return node;
        }

        // TODO: Need to test
        [[nodiscard]]
        static constexpr auto inorder_successor(
            struct node_base* node
        ) noexcept -> struct node_base* {
            // Case 1: The node has a right child. Return the leftmost 
            // node relative to that right child.
            if (node->has_right()) {
                return leftmost(node->right);
            }

            // Case 2: The node has no right child. Climb back up the tree
            // until a node with a right child is encountered.
            while (!node->is_root() && !node->has_right()) {
                node = node->parent;
            }
            return node;
        }
        
        // TODO: Need to test
        [[nodiscard]]
        static constexpr auto inorder_predecessor(
            struct node_base* node
        ) noexcept -> struct node_base* {
            // Case 1: The node has a left child. Return the rightmost 
            // node relative to that left child.
            if (node->has_left()) {
                return rightmost(node->left);
            }

            // Case 2: The node has no left child. Climb back up the tree
            // until a node with a left child is encountered.
            while (!node->is_root() && !node->has_left()) {
                node = node->parent;
            }
            return node;
        }
        
        // ── Methods ─────────────────────────────────────────────────────────
        // TODO: Need to test
        [[nodiscard]]
        constexpr auto is_root() const noexcept -> bool {
            return this->parent == nullptr;
        }

        // TODO: Need to test
        [[nodiscard]]
        constexpr auto is_left() const noexcept -> bool {
            return !this->is_root() && this == this->parent->left;
        }

        // TODO: Need to test
        [[nodiscard]]
        constexpr auto is_right() const noexcept -> bool {
            return !this->is_root() && this == this->parent->right;
        }

        // TODO: Need to test
        [[nodiscard]]
        constexpr auto has_left() const noexcept -> bool {
            return this->left != nullptr;
        }

        // TODO: Need to test
        [[nodiscard]]
        constexpr auto has_right() const noexcept -> bool {
            return this->right != nullptr;
        }
    };
} // namespace collections::detail::btree

#endif // #ifndef COLLECTIONS_DETAIL_BTREE_NODE_BASE_HPP
