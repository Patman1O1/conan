#ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_HOOK_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_HOOK_HPP

// ISO C++ Includes
#include <compare>
#include <concepts>

// Local Includes
#include "containers/detail/intrusive_circular_list/node_base.hpp"

namespace containers::detail::intrusive_circular_list {
    // ── `struct hook_traits` Forward Declaration ────────────────────────────
    template<typename, typename>
    struct hook_traits;
} // namespace containers::detail::intrusive_circular_list

namespace containers {
    // ── `class intrusive_circular_list_hook` Definition ─────────────────────
    // Lets objects of a class that publicly inherits from this be elements of
    // an `intrusive_circular_list` with the same `Tag`. A class can inherit
    // several hooks with different tags, and its objects can then be in one
    // list for each tag at the same time.
    //
    // An object must not be destroyed while it is in a list.
    template<typename Tag = void>
    class intrusive_circular_list_hook
        : private detail::intrusive_circular_list::node_base {
    private:
        // ── Friends ─────────────────────────────────────────────────────────
        template<typename, typename>
        friend struct detail::intrusive_circular_list::hook_traits;

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr intrusive_circular_list_hook() noexcept = default;

        // Being in a list isn't part of an object's value, so a copy starts
        // out in no list. Moving does the same, and leaves `other` where it
        // is.
        constexpr intrusive_circular_list_hook(
            const intrusive_circular_list_hook&
        ) noexcept : node_base() {}

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~intrusive_circular_list_hook() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        // Both objects stay in the lists they are in.
        constexpr auto operator=(
            const intrusive_circular_list_hook&
        ) noexcept -> intrusive_circular_list_hook& {
            return *this;
        }

        // Hooks always compare equal, so that a class that inherits from one
        // can default its comparisons. These only accept hooks themselves;
        // otherwise they would also compare objects of a class that has no
        // comparisons, and call them all equal.
        template<std::same_as<intrusive_circular_list_hook> Hook>
        [[nodiscard]]
        friend constexpr auto operator==(
            const Hook&,
            const Hook&
        ) noexcept -> bool {
            return true;
        }

        template<std::same_as<intrusive_circular_list_hook> Hook>
        [[nodiscard]]
        friend constexpr auto operator<=>(
            const Hook&,
            const Hook&
        ) noexcept -> std::strong_ordering {
            return std::strong_ordering::equal;
        }

        // ── Methods ─────────────────────────────────────────────────────────
        // Whether this object is in a list with this `Tag`.
        [[nodiscard]]
        constexpr auto is_linked() const noexcept -> bool {
            return this->links_.has_next();
        }
    };
} // namespace containers

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_CIRCULAR_LIST_HOOK_HPP
