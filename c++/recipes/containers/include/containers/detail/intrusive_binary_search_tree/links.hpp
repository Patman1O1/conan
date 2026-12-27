#ifndef CONTAINERS_DETAIL_INTRUSIVE_BINARY_SEARCH_TREE_LINKS_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_BINARY_SEARCH_TREE_LINKS_HPP

namespace containers::detail::intrusive_binary_search_tree {
    // ── `struct links` Definition ───────────────────────────────────────────
    // The links of a hook. A tree also has one hook that isn't part of an
    // element, its sentinel, which is the end position. The sentinel is the
    // only hook in a tree with no parent. Its `left` is the root and its
    // `right` is the last hook, both null if the tree is empty.
    //
    // A hook keeps these in one member, instead of inheriting them, so that
    // their names can't clash with those of an element's other members.
    template<typename Hook>
    struct links {
        // ── Fields ──────────────────────────────────────────────────────────
        Hook* parent = nullptr;

        Hook* left = nullptr;

        Hook* right = nullptr;

        // ── Operators ───────────────────────────────────────────────────────
        [[nodiscard]]
        friend constexpr auto operator==(
            const struct links&,
            const struct links&
        ) noexcept -> bool = default;

        // ── Static Methods ──────────────────────────────────────────────────
        // The first hook of the subtree under `hook`.
        [[nodiscard]]
        static constexpr auto min(Hook* hook) noexcept -> Hook* {
            while (hook->links_.has_left()) {
                hook = hook->links_.left;
            }
            return hook;
        }

        // The last hook of the subtree under `hook`.
        [[nodiscard]]
        static constexpr auto max(Hook* hook) noexcept -> Hook* {
            while (hook->links_.has_right()) {
                hook = hook->links_.right;
            }
            return hook;
        }

        // The hook after `hook` in the tree's order, which is the sentinel if
        // `hook` is the last. `hook` must not be the sentinel itself.
        [[nodiscard]]
        static constexpr auto next(Hook* hook) noexcept -> Hook* {
            if (hook->links_.has_right()) {
                return min(hook->links_.right);
            }

            // The root is the sentinel's left child, so this stops there.
            while (hook != hook->links_.parent->links_.left) {
                hook = hook->links_.parent;
            }
            return hook->links_.parent;
        }

        // The hook before `hook` in the tree's order, or null if `hook` is the
        // first.
        [[nodiscard]]
        static constexpr auto prev(Hook* hook) noexcept -> Hook* {
            if (!hook->links_.has_parent()) {
                return hook->links_.right;
            }

            if (hook->links_.has_left()) {
                return max(hook->links_.left);
            }

            while (
                hook->links_.has_parent() &&
                hook == hook->links_.parent->links_.left
            ) {
                hook = hook->links_.parent;
            }
            return hook->links_.parent;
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
    };
} // namespace containers::detail::intrusive_binary_search_tree

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_BINARY_SEARCH_TREE_LINKS_HPP
