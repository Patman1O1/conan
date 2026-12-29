#ifndef CONTAINERS_DETAIL_SET_NODE_BASE_HPP
#define CONTAINERS_DETAIL_SET_NODE_BASE_HPP

// ISO C++ Includes
#include <utility>

namespace containers::detail::set {
    // ── `struct node_base` Definition ───────────────────────────────────────
    // The links of a node. A tree also has one `node_base` with no value, its
    // sentinel, which is the end position. The sentinel is the only node in a
    // tree with no parent. Its `left` is the root and its `right` is the last
    // node, both null if the tree is empty.
    //
    // The nodes form a red-black tree. Each is red or black, the root is
    // black, no red node has a red child, and every path from the root down to
    // a missing child passes the same number of black nodes. So no path is
    // more than twice as long as another, which keeps the whole tree short.
    struct node_base {
        // ── Fields ──────────────────────────────────────────────────────────
        struct node_base* parent;

        struct node_base* left;

        struct node_base* right;

        // Whether this node is red, and not black. The sentinel is black.
        bool red;

        // ── Constructors ────────────────────────────────────────────────────
        constexpr node_base() noexcept : parent(nullptr),
                                         left(nullptr),
                                         right(nullptr),
                                         red(false) {}

        constexpr node_base(
            struct node_base* const parent,
            struct node_base* const left,
            struct node_base* const right,
            const bool red = false
        ) noexcept : parent(parent),
                     left(left),
                     right(right),
                     red(red) {}

        constexpr node_base(const struct node_base&) noexcept = default;

        constexpr node_base(
            struct node_base&& other
        ) noexcept : parent(std::exchange(other.parent, nullptr)),
                     left(std::exchange(other.left, nullptr)),
                     right(std::exchange(other.right, nullptr)),
                     red(std::exchange(other.red, false)) {}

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
            this->red = std::exchange(other.red, false);
            return *this;
        }

        [[nodiscard]]
        friend constexpr auto operator==(
            const struct node_base&,
            const struct node_base&
        ) noexcept -> bool = default;

        // ── Static Methods ──────────────────────────────────────────────────
        // Whether `node` is red. It may be null, which counts as black.
        [[nodiscard]]
        static constexpr auto is_red(
            const struct node_base* const node
        ) noexcept -> bool {
            return node != nullptr && node->red;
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
        // and this node down to its left. The order stays the same. The two
        // nodes also trade colors, so nothing changes for the nodes above.
        // Returns the node now on top.
        constexpr auto rotate_left() noexcept -> struct node_base* {
            struct node_base* const top = this->right;
            this->replace_with(top);

            this->right = top->left;
            if (this->has_right()) {
                this->right->parent = this;
            }
            top->left = this;
            this->parent = top;

            std::swap(this->red, top->red);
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

            std::swap(this->red, top->red);
            return top;
        }

        // Rebalances the tree after this node, which must have no children,
        // was linked into it.
        constexpr void rebalance_inserted() noexcept {
            // A red node adds nothing to any path's count of black nodes, so
            // the only thing that can be wrong is a red parent.
            struct node_base* node = this;
            node->red = true;
            while (node->parent->red) {
                // The root is black, so a red parent has a parent too.
                struct node_base* const upper = node->parent;
                struct node_base* const top = upper->parent;
                const bool on_left = upper == top->left;
                struct node_base* const uncle =
                    on_left ? top->right : top->left;

                if (is_red(uncle)) {
                    // Move the red up two levels, and look again from there.
                    upper->red = false;
                    uncle->red = false;
                    top->red = true;
                    node = top;
                } else if (on_left) {
                    // If this is an inner node, one rotation would only move
                    // it across, so bring it to the outside first.
                    if (node == upper->right) {
                        upper->rotate_left();
                    }
                    top->rotate_right();
                    return;
                } else {
                    if (node == upper->left) {
                        upper->rotate_right();
                    }
                    top->rotate_left();
                    return;
                }
            }

            if (!node->parent->has_parent()) {
                node->red = false;
            }
        }

        // Takes this node out of its tree and rebalances what is left. Every
        // other element stays in its own node. This doesn't update the
        // sentinel's link to the last node.
        constexpr void unlink() noexcept {
            // The place that ends up with one node fewer: what is there now,
            // which may be null, and the node above it.
            struct node_base* child;
            struct node_base* above;
            bool lost_red;
            if (this->has_left() && this->has_right()) {
                // Nothing is to the left of the next node, so it can take
                // this one's place and color.
                struct node_base* const following = this->right->min();
                child = following->right;
                lost_red = following->red;
                if (following == this->right) {
                    above = following;
                } else {
                    above = following->parent;
                    following->replace_with(child);
                    following->right = this->right;
                    following->right->parent = following;
                }
                this->replace_with(following);
                following->left = this->left;
                following->left->parent = following;
                following->red = this->red;
            } else {
                child = this->has_left() ? this->left : this->right;
                above = this->parent;
                lost_red = this->red;
                this->replace_with(child);
            }

            *this = node_base();
            if (!lost_red) {
                rebalance_erased(child, above);
            }
        }

    private:
        // ── Static Methods (Private) ────────────────────────────────────────
        // Rebalances the tree after the paths through `node`, a child of
        // `above` that may be null, lost a black node.
        static constexpr void rebalance_erased(
            struct node_base* node,
            struct node_base* above
        ) noexcept {
            // If `node` is red, making it black is enough. If it is the root,
            // every path lost a black node, so they still match.
            while (!is_red(node) && above->has_parent()) {
                // The paths through the sibling have a black node more, so it
                // is never null.
                const bool on_left = node == above->left;
                struct node_base* sibling =
                    on_left ? above->right : above->left;

                if (sibling->red) {
                    // Swap it for one of its children, which are black.
                    if (on_left) {
                        above->rotate_left();
                        sibling = above->right;
                    } else {
                        above->rotate_right();
                        sibling = above->left;
                    }
                }

                if (!is_red(sibling->left) && !is_red(sibling->right)) {
                    // Take a black node from the sibling's paths too, which
                    // leaves everything under `above` short of one.
                    sibling->red = true;
                    node = above;
                    above = above->parent;
                    continue;
                }

                // Move a black node across from the sibling's side, and make
                // up for it there with the outer red node. If only the inner
                // one is red, bring it to the outside first.
                if (on_left) {
                    if (!is_red(sibling->right)) {
                        sibling = sibling->rotate_right();
                    }
                    sibling->right->red = false;
                    above->rotate_left();
                } else {
                    if (!is_red(sibling->left)) {
                        sibling = sibling->rotate_left();
                    }
                    sibling->left->red = false;
                    above->rotate_right();
                }
                return;
            }

            if (node != nullptr) {
                node->red = false;
            }
        }
    };
} // namespace containers::detail::set

#endif // #ifndef CONTAINERS_DETAIL_SET_NODE_BASE_HPP
