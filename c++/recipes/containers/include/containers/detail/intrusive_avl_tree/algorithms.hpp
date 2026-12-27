#ifndef CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_ALGORITHMS_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_ALGORITHMS_HPP

// ISO C++ Includes
#include <algorithm>

// Local Includes
#include "containers/detail/intrusive_avl_tree/hook_base.hpp"

namespace containers::detail::intrusive_avl_tree {
    // ── `struct algorithms` Definition ──────────────────────────────────────
    // Moves around in a tree and keeps it balanced, by its links alone. These
    // would be methods of `hook_base` if elements didn't inherit from it.
    struct algorithms {
        // ── Static Methods ──────────────────────────────────────────────────
        // The height of the subtree under `node`, which may be null.
        [[nodiscard]]
        static constexpr auto height_of(
            const struct hook_base* const node
        ) noexcept -> int {
            return node == nullptr ? 0 : node->links_.height;
        }

        // The first node of the subtree under `node`.
        [[nodiscard]]
        static constexpr auto min(
            struct hook_base* node
        ) noexcept -> struct hook_base* {
            while (node->links_.has_left()) {
                node = node->links_.left;
            }
            return node;
        }

        // The last node of the subtree under `node`.
        [[nodiscard]]
        static constexpr auto max(
            struct hook_base* node
        ) noexcept -> struct hook_base* {
            while (node->links_.has_right()) {
                node = node->links_.right;
            }
            return node;
        }

        // The node after `node` in the tree's order, which is the sentinel if
        // `node` is the last. It must not be the sentinel itself.
        [[nodiscard]]
        static constexpr auto next(
            struct hook_base* node
        ) noexcept -> struct hook_base* {
            if (node->links_.has_right()) {
                return min(node->links_.right);
            }

            // The root is the sentinel's left child, so this stops there.
            while (node != node->links_.parent->links_.left) {
                node = node->links_.parent;
            }
            return node->links_.parent;
        }

        // The node before `node` in the tree's order, or null if `node` is the
        // first.
        [[nodiscard]]
        static constexpr auto prev(
            struct hook_base* node
        ) noexcept -> struct hook_base* {
            if (!node->links_.has_parent()) {
                return node->links_.right;
            }

            if (node->links_.has_left()) {
                return max(node->links_.left);
            }

            while (
                node->links_.has_parent() &&
                node == node->links_.parent->links_.left
            ) {
                node = node->links_.parent;
            }
            return node->links_.parent;
        }

        // How much taller the left subtree of `node` is than the right. It is
        // negative if the right one is taller.
        [[nodiscard]]
        static constexpr auto balance(
            const struct hook_base* const node
        ) noexcept -> int {
            return height_of(node->links_.left) -
                height_of(node->links_.right);
        }

        // Works out the height of `node` from its children's.
        static constexpr void update_height(
            struct hook_base* const node
        ) noexcept {
            node->links_.height = std::max(
                height_of(node->links_.left),
                height_of(node->links_.right)
            ) + 1;
        }

        // Puts the subtree `with`, which may be null, in the place of the one
        // under `node`, which must have a parent. That may be the sentinel.
        static constexpr void replace(
            struct hook_base* const node,
            struct hook_base* const with
        ) noexcept {
            struct hook_base* const parent = node->links_.parent;

            // The sentinel's right isn't a child, but the root is also its
            // left, which is checked first.
            if (node == parent->links_.left) {
                parent->links_.left = with;
            } else {
                parent->links_.right = with;
            }

            if (with != nullptr) {
                with->links_.parent = parent;
            }
        }

        // Moves the right child of `node`, which must exist, up into the place
        // of `node`, and `node` down to its left. The order stays the same.
        // Returns the node now on top.
        static constexpr auto rotate_left(
            struct hook_base* const node
        ) noexcept -> struct hook_base* {
            struct hook_base* const top = node->links_.right;
            replace(node, top);

            node->links_.right = top->links_.left;
            if (node->links_.has_right()) {
                node->links_.right->links_.parent = node;
            }
            top->links_.left = node;
            node->links_.parent = top;

            update_height(node);
            update_height(top);
            return top;
        }

        // The mirror image of `rotate_left`.
        static constexpr auto rotate_right(
            struct hook_base* const node
        ) noexcept -> struct hook_base* {
            struct hook_base* const top = node->links_.left;
            replace(node, top);

            node->links_.left = top->links_.right;
            if (node->links_.has_left()) {
                node->links_.left->links_.parent = node;
            }
            top->links_.right = node;
            node->links_.parent = top;

            update_height(node);
            update_height(top);
            return top;
        }

        // Corrects the height of `node`, and rotates if one of its subtrees is
        // two taller than the other. Both subtrees must already be balanced.
        // Returns the node now on top.
        static constexpr auto rebalance(
            struct hook_base* const node
        ) noexcept -> struct hook_base* {
            const int difference = balance(node);
            if (difference > 1) {
                // If the left child's right subtree is the tall one, one
                // rotation would only move it across, so shorten it first.
                if (balance(node->links_.left) < 0) {
                    rotate_left(node->links_.left);
                }
                return rotate_right(node);
            }

            if (difference < -1) {
                if (balance(node->links_.right) > 0) {
                    rotate_right(node->links_.right);
                }
                return rotate_left(node);
            }

            update_height(node);
            return node;
        }
    };
} // namespace containers::detail::intrusive_avl_tree

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_ALGORITHMS_HPP
