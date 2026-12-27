#ifndef CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_HOOK_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_HOOK_HPP

// ISO C++ Includes
#include <compare>
#include <concepts>

// Local Includes
#include "containers/detail/intrusive_avl_tree/hook_base.hpp"

namespace containers::detail::intrusive_avl_tree {
    // ── `struct hook_access` Forward Declaration ────────────────────────────
    template<typename, typename>
    struct hook_access;
} // namespace containers::detail::intrusive_avl_tree

namespace containers {
    // ── `class intrusive_avl_tree_hook` Definition ──────────────────────────
    // Lets an object be an element of an `intrusive_avl_tree`. The object's
    // class must publicly inherit from this.
    //
    // A hook can be in one tree at a time. To put an object in several trees
    // at once, inherit from a hook for each, and give each a different `Tag`.
    // Any type will do as a tag, even an incomplete one. `is_linked` must then
    // be qualified with the hook it is for.
    //
    // An object must not be destroyed while it is linked.
    template<typename Tag = void>
    class intrusive_avl_tree_hook :
        private detail::intrusive_avl_tree::hook_base {
        // ── Friends ─────────────────────────────────────────────────────────
        template<typename, typename>
        friend struct detail::intrusive_avl_tree::hook_access;

    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using tag_type = Tag;

        // ── Constructors ────────────────────────────────────────────────────
        constexpr intrusive_avl_tree_hook() noexcept = default;

        // Being in a tree is not part of an object's value, so a copy isn't
        // linked. There is no move constructor, so moving does the same, and
        // leaves the original linked.
        constexpr intrusive_avl_tree_hook(
            const intrusive_avl_tree_hook&
        ) noexcept : hook_base() {}

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~intrusive_avl_tree_hook() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        // Leaves both objects linked or not, as they were.
        constexpr auto operator=(
            const intrusive_avl_tree_hook&
        ) noexcept -> intrusive_avl_tree_hook& { return *this; }

        // Being in a tree isn't compared either, so all hooks are equal. That
        // lets an object's class default its own comparisons. These only take
        // hooks themselves, or else they would compare any two objects whose
        // class has no comparisons, and find them equal.
        template<std::same_as<intrusive_avl_tree_hook> Hook>
        [[nodiscard]]
        friend constexpr auto operator==(
            const Hook&,
            const Hook&
        ) noexcept -> bool { return true; }

        template<std::same_as<intrusive_avl_tree_hook> Hook>
        [[nodiscard]]
        friend constexpr auto operator<=>(
            const Hook&,
            const Hook&
        ) noexcept -> std::strong_ordering {
            return std::strong_ordering::equal;
        }

        // ── Methods ─────────────────────────────────────────────────────────
        // Whether the object is in a tree.
        [[nodiscard]]
        constexpr auto is_linked() const noexcept -> bool {
            return this->links_.has_parent();
        }
    };
} // namespace containers

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_AVL_TREE_HOOK_HPP
