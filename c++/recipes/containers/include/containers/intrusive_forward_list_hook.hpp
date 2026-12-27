#ifndef CONTAINERS_INTRUSIVE_FORWARD_LIST_HOOK_HPP
#define CONTAINERS_INTRUSIVE_FORWARD_LIST_HOOK_HPP

// ISO C++ Includes
#include <compare>
#include <concepts>

// Local Includes
#include "containers/detail/intrusive_forward_list/links.hpp"

namespace containers {
    // ── `class intrusive_forward_list` Forward Declaration ──────────────────
    template<typename, typename>
    class intrusive_forward_list;
} // namespace containers

namespace containers::detail::intrusive_forward_list {
    // ── `class iterator` Forward Declaration ────────────────────────────────
    template<typename, typename>
    class iterator;

    // ── `class const_iterator` Forward Declaration ──────────────────────────
    template<typename, typename>
    class const_iterator;
} // namespace containers::detail::intrusive_forward_list

namespace containers {
    // ── `class intrusive_forward_list_hook` Definition ──────────────────────
    // What a type must publicly inherit for its objects to be linked into an
    // `intrusive_forward_list` with the same `Tag`. `Tag` is only a name, and
    // may be incomplete. A type can inherit hooks with different tags, and
    // its objects can then be in one list for each.
    //
    // The hook belongs to the object, not to its value: a copied or moved-to
    // object is in no list, and assigning to an object leaves it in its list.
    // An object must be removed from its list before it is destroyed.
    template<typename Tag = void>
    class intrusive_forward_list_hook {
        // ── Friends ─────────────────────────────────────────────────────────
        template<typename, typename>
        friend class intrusive_forward_list;

        template<typename, typename>
        friend class detail::intrusive_forward_list::iterator;

        template<typename, typename>
        friend class detail::intrusive_forward_list::const_iterator;

        // ── Fields ──────────────────────────────────────────────────────────
        detail::intrusive_forward_list::links<
            intrusive_forward_list_hook
        > links_;

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr intrusive_forward_list_hook() noexcept : links_{this} {}

        // Also serves as the move constructor, as moving can't tell the
        // element before `other` to point here instead.
        constexpr intrusive_forward_list_hook(
            const intrusive_forward_list_hook&
        ) noexcept : links_{this} {}

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~intrusive_forward_list_hook() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const intrusive_forward_list_hook&
        ) noexcept -> intrusive_forward_list_hook& { return *this; }

        // Hooks always compare equal, so a type that inherits one can still
        // default its own comparisons. These accept only hooks themselves;
        // otherwise every type that inherits one would become comparable.
        template<std::same_as<intrusive_forward_list_hook> Hook>
        [[nodiscard]]
        friend constexpr auto operator==(
            const Hook&,
            const Hook&
        ) noexcept -> bool { return true; }

        template<std::same_as<intrusive_forward_list_hook> Hook>
        [[nodiscard]]
        friend constexpr auto operator<=>(
            const Hook&,
            const Hook&
        ) noexcept -> std::strong_ordering {
            return std::strong_ordering::equal;
        }

        // ── Methods ─────────────────────────────────────────────────────────
        // Whether the object is in a list.
        [[nodiscard]]
        constexpr auto is_linked() const noexcept -> bool {
            return this->links_.next != this;
        }
    };
} // namespace containers

#endif // #ifndef CONTAINERS_INTRUSIVE_FORWARD_LIST_HOOK_HPP
