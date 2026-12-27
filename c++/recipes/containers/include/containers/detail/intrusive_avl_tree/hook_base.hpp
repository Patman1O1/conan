#ifndef CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_HOOK_BASE_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_HOOK_BASE_HPP

namespace containers::detail::intrusive_avl_tree {
    // ── `struct hook_base` Forward Declaration ──────────────────────────────
    struct hook_base;

    // ── `struct links` Definition ───────────────────────────────────────────
    // Where a hook is in a tree. All pointers are null if it isn't in one.
    struct links {
        // ── Fields ──────────────────────────────────────────────────────────
        struct hook_base* parent = nullptr;

        struct hook_base* left = nullptr;

        struct hook_base* right = nullptr;

        // The most hooks on any path down from this one, counting this one.
        // Unused in the sentinel. An `int` is plenty, because the height only
        // grows with the logarithm of the size.
        int height = 1;

        // ── Operators ───────────────────────────────────────────────────────
        [[nodiscard]]
        friend constexpr auto operator==(
            const struct links&,
            const struct links&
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
    };

    // ── `struct hook_base` Definition ───────────────────────────────────────
    // What a tree links together. It is the part of a hook that doesn't depend
    // on the tag, so all trees share the code in `algorithms`.
    //
    // A tree also has one `hook_base` that is in no element, its sentinel,
    // which is the end position. The sentinel is the only one in a tree with
    // no parent. Its `left` is the root and its `right` is the last element's,
    // both null if the tree is empty.
    //
    // Elements inherit from this, so it has a single member with an unusual
    // name. Members called `left` or `height` could clash with the element's
    // own.
    struct hook_base {
        // ── Fields ──────────────────────────────────────────────────────────
        struct links links_;
    };
} // namespace containers::detail::intrusive_avl_tree

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_HOOK_BASE_HPP
