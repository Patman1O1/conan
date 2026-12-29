#ifndef CONTAINERS_DETAIL_INTRUSIVE_BINARY_SEARCH_TREE_HOOK_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_BINARY_SEARCH_TREE_HOOK_HPP

// ISO C++ Includes
#include <compare>
#include <concepts>

// Local Includes
#include "containers/detail/intrusive_binary_search_tree/links.hpp"

namespace containers {
    // ── `class intrusive_binary_search_tree` Forward Declaration ────────────
    template<typename, typename, typename>
    class intrusive_binary_search_tree;

    // ── `class intrusive_binary_search_tree_hook` Definition ────────────────
    // What a type must publicly inherit for its objects to be elements of an
    // `intrusive_binary_search_tree` with the same `Tag`. A type can inherit
    // several hooks with different tags, and then each of its objects can be
    // in one tree for each tag.
    //
    // The links say where an object is, and aren't part of its value. So a
    // copy of an object isn't in any tree, assigning to an object leaves it
    // where it is, and hooks always compare equal.
    //
    // An object must be taken out of its tree before it is destroyed.
    template<typename Tag = void>
    class intrusive_binary_search_tree_hook {
    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using links_type = detail::intrusive_binary_search_tree::links<
            intrusive_binary_search_tree_hook
        >;

        // ── Friends ─────────────────────────────────────────────────────────
        template<typename, typename, typename>
        friend class intrusive_binary_search_tree;

        friend links_type;

        // ── Fields ──────────────────────────────────────────────────────────
        links_type links_;

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr intrusive_binary_search_tree_hook() noexcept = default;

        constexpr intrusive_binary_search_tree_hook(
            const intrusive_binary_search_tree_hook&
        ) noexcept {}

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~intrusive_binary_search_tree_hook() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const intrusive_binary_search_tree_hook&
        ) noexcept -> intrusive_binary_search_tree_hook& { return *this; }

        // These let a type with a hook default its own comparisons. They take
        // nothing but hooks, or else a type without comparisons would get
        // these, and all its objects would be equal.
        template<std::same_as<intrusive_binary_search_tree_hook> Hook>
        [[nodiscard]]
        friend constexpr auto operator==(
            const Hook&,
            const Hook&
        ) noexcept -> bool { return true; }

        template<std::same_as<intrusive_binary_search_tree_hook> Hook>
        [[nodiscard]]
        friend constexpr auto operator<=>(
            const Hook&,
            const Hook&
        ) noexcept -> std::strong_ordering {
            return std::strong_ordering::equal;
        }

        // ── Methods ─────────────────────────────────────────────────────────
        // Whether this object is in a tree with this hook's tag.
        [[nodiscard]]
        constexpr auto is_linked() const noexcept -> bool {
            return this->links_.has_parent();
        }
    };
} // namespace containers

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_BINARY_SEARCH_TREE_HOOK_HPP
