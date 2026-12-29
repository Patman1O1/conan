#ifndef CONTAINERS_DETAIL_MAP_NODE_BASE_HPP
#define CONTAINERS_DETAIL_MAP_NODE_BASE_HPP

// ISO C++ Includes
#include <utility>

namespace containers::detail::map {
    // ── `enum class node_color` Definition ──────────────────────────────────
    // The colors of a red-black tree's nodes.
    enum class node_color : unsigned char { red, black };

    // ── `struct node_base` Definition ───────────────────────────────────────
    // The links of a node. A map keeps its nodes in a red-black tree. The tree
    // also has one `node_base` with no value, its sentinel, which is the end
    // position. The sentinel is the only node in a tree with no parent. Its
    // `left` is the root and its `right` is the last node, both null if the
    // tree is empty.
    //
    // Two rules keep the tree short. A red node's parent is black, and every
    // path from a node down to a null link has the same number of black
    // nodes. No path is then more than twice as long as another.
    struct node_base {
        // ── Fields ──────────────────────────────────────────────────────────
        struct node_base* parent;

        struct node_base* left;

        struct node_base* right;

        // The root and the sentinel are always black in a balanced tree.
        node_color color;

        // ── Constructors ────────────────────────────────────────────────────
        constexpr node_base() noexcept : parent(nullptr),
                                         left(nullptr),
                                         right(nullptr),
                                         color(node_color::black) {}

        constexpr node_base(
            struct node_base* const parent,
            struct node_base* const left,
            struct node_base* const right,
            const node_color color = node_color::black
        ) noexcept : parent(parent),
                     left(left),
                     right(right),
                     color(color) {}

        constexpr node_base(const struct node_base&) noexcept = default;

        constexpr node_base(
            struct node_base&& other
        ) noexcept : parent(std::exchange(other.parent, nullptr)),
                     left(std::exchange(other.left, nullptr)),
                     right(std::exchange(other.right, nullptr)),
                     color(std::exchange(other.color, node_color::black)) {}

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
            this->color = std::exchange(other.color, node_color::black);
            return *this;
        }

        [[nodiscard]]
        friend constexpr auto operator==(
            const struct node_base&,
            const struct node_base&
        ) noexcept -> bool = default;

        // ── Static Methods ──────────────────────────────────────────────────
        // Whether `node`, which may be null, is red. A null link counts as
        // black.
        [[nodiscard]]
        static constexpr auto is_red(
            const struct node_base* const node
        ) noexcept -> bool {
            return node != nullptr && node->color == node_color::red;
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
        // and this node down to its left. The order and the colors stay the
        // same.
        constexpr void rotate_left() noexcept {
            struct node_base* const top = this->right;
            this->replace_with(top);

            this->right = top->left;
            if (this->has_right()) {
                this->right->parent = this;
            }
            top->left = this;
            this->parent = top;
        }

        // The mirror image of `rotate_left`.
        constexpr void rotate_right() noexcept {
            struct node_base* const top = this->left;
            this->replace_with(top);

            this->left = top->right;
            if (this->has_left()) {
                this->left->parent = this;
            }
            top->right = this;
            this->parent = top;
        }

        // Restores the two rules after this node was put in place of a null
        // link. Colors it red, then recolors and rotates the nodes above it.
        constexpr void rebalance_inserted() noexcept {
            struct node_base* node = this;
            node->color = node_color::red;

            // The root is black, so a red parent isn't the root, and has a
            // parent that isn't the sentinel.
            while (is_red(node->parent)) {
                struct node_base* parent = node->parent;
                struct node_base* const grandparent = parent->parent;
                const bool on_left = parent == grandparent->left;
                struct node_base* const uncle =
                    on_left ? grandparent->right : grandparent->left;

                if (is_red(uncle)) {
                    // Move the red up two levels, and look again from there.
                    parent->color = node_color::black;
                    uncle->color = node_color::black;
                    grandparent->color = node_color::red;
                    node = grandparent;
                    continue;
                }

                // If the two red nodes lean different ways, one rotation
                // would only move them across, so line them up first.
                if (on_left && node == parent->right) {
                    parent->rotate_left();
                    parent = node;
                } else if (!on_left && node == parent->left) {
                    parent->rotate_right();
                    parent = node;
                }

                parent->color = node_color::black;
                grandparent->color = node_color::red;
                if (on_left) {
                    grandparent->rotate_right();
                } else {
                    grandparent->rotate_left();
                }
                return;
            }

            // The red may have moved up to the root, which must be black.
            if (!node->parent->has_parent()) {
                node->color = node_color::black;
            }
        }

        // Restores the two rules after a black node was taken out from under
        // this one. `node`, which may be null, is what took its place, so
        // paths through it are a black node short. This may be the sentinel,
        // if the root was taken out.
        constexpr void rebalance_erased(struct node_base* node) noexcept {
            struct node_base* parent = this;
            while (parent->has_parent() && !is_red(node)) {
                // Paths through the sibling have more black nodes, so there
                // is one, and `node` can't be mistaken for it if it's null.
                const bool on_left = node == parent->left;
                struct node_base* sibling =
                    on_left ? parent->right : parent->left;

                if (is_red(sibling)) {
                    // Swap it for one of its children, which are black.
                    sibling->color = node_color::black;
                    parent->color = node_color::red;
                    if (on_left) {
                        parent->rotate_left();
                        sibling = parent->right;
                    } else {
                        parent->rotate_right();
                        sibling = parent->left;
                    }
                }

                struct node_base* const inner =
                    on_left ? sibling->left : sibling->right;
                struct node_base* outer =
                    on_left ? sibling->right : sibling->left;

                if (!is_red(inner) && !is_red(outer)) {
                    // Make the sibling's paths a black node short too, and
                    // correct them all from the parent.
                    sibling->color = node_color::red;
                    node = parent;
                    parent = node->parent;
                    continue;
                }

                // Moving the parent down adds a black node on this side. The
                // outer child makes up for the one its side loses, so it must
                // be the red one.
                if (!is_red(outer)) {
                    inner->color = node_color::black;
                    sibling->color = node_color::red;
                    if (on_left) {
                        sibling->rotate_right();
                    } else {
                        sibling->rotate_left();
                    }
                    outer = sibling;
                    sibling = inner;
                }

                sibling->color = parent->color;
                parent->color = node_color::black;
                outer->color = node_color::black;
                if (on_left) {
                    parent->rotate_left();
                } else {
                    parent->rotate_right();
                }
                return;
            }

            if (node != nullptr) {
                node->color = node_color::black;
            }
        }
    };
} // namespace containers::detail::map

#endif // #ifndef CONTAINERS_DETAIL_MAP_NODE_BASE_HPP
