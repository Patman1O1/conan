#ifndef CONTAINERS_INTRUSIVE_CIRCULAR_FORWARD_LIST_HOOK_HPP
#define CONTAINERS_INTRUSIVE_CIRCULAR_FORWARD_LIST_HOOK_HPP

// ISO C Includes
#include <cassert>

// ISO C++ Includes
#include <compare>
#include <concepts>

// Local Includes
#include "containers/detail/intrusive_circular_forward_list/node_base.hpp"

namespace containers::detail::intrusive_circular_forward_list {
    // ── `struct node_traits` Forward Declaration ────────────────────────────
    template<typename, typename>
    struct node_traits;
} // namespace containers::detail::intrusive_circular_forward_list

namespace containers {
    // ── `class intrusive_circular_forward_list_hook` Definition ─────────────
    // What a type must publicly inherit for its objects to be elements of an
    // `intrusive_circular_forward_list` with the same `Tag`. It holds the link
    // to the next element.
    //
    // An object can be in one list per hook. To be in several at once, it
    // inherits several hooks with different tags, which can be any types, even
    // incomplete ones. `is_linked()` must then name the hook it is about:
    // `object.intrusive_circular_forward_list_hook<Tag>::is_linked()`.
    //
    // The link belongs to the object's place in a list and not to its value,
    // so copying or moving an object doesn't copy, move or change any links,
    // and hooks always compare equal. An element can thus default its `==` and
    // `<=>`.
    template<typename Tag = void>
    class intrusive_circular_forward_list_hook :
        private detail::intrusive_circular_forward_list::node_base {
    private:
        // ── Friends ─────────────────────────────────────────────────────────
        template<typename, typename>
        friend struct detail::intrusive_circular_forward_list::node_traits;

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr intrusive_circular_forward_list_hook() noexcept = default;

        // The new hook is in no list, even if the other one is.
        constexpr intrusive_circular_forward_list_hook(
            const intrusive_circular_forward_list_hook&
        ) noexcept : detail::intrusive_circular_forward_list::node_base() {}

        // ── Destructor ──────────────────────────────────────────────────────
        // An object must be removed from its list before it is destroyed. The
        // list may also be destroyed first, which removes all its elements.
        constexpr ~intrusive_circular_forward_list_hook() noexcept {
            assert(!this->is_linked());
        }

        // ── Operators ───────────────────────────────────────────────────────
        // Both hooks stay where they are.
        constexpr auto operator=(
            const intrusive_circular_forward_list_hook&
        ) noexcept -> intrusive_circular_forward_list_hook& { return *this; }

        // Only for hooks themselves: an element that has no comparison of its
        // own must not be compared as a hook.
        template<std::same_as<intrusive_circular_forward_list_hook> Hook>
        [[nodiscard]]
        friend constexpr auto operator==(
            const Hook&,
            const Hook&
        ) noexcept -> bool { return true; }

        template<std::same_as<intrusive_circular_forward_list_hook> Hook>
        [[nodiscard]]
        friend constexpr auto operator<=>(
            const Hook&,
            const Hook&
        ) noexcept -> std::strong_ordering {
            return std::strong_ordering::equal;
        }

        // ── Methods ─────────────────────────────────────────────────────────
        // Whether the object is in a list through this hook.
        [[nodiscard]]
        constexpr auto is_linked() const noexcept -> bool {
            // The last element of a list links to the list itself, so every
            // element has a next node.
            return this->links_.has_next();
        }
    };
} // namespace containers

#endif // #ifndef CONTAINERS_INTRUSIVE_CIRCULAR_FORWARD_LIST_HOOK_HPP
