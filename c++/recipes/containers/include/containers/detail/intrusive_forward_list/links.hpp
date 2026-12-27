#ifndef CONTAINERS_DETAIL_INTRUSIVE_FORWARD_LIST_LINKS_HPP
#define CONTAINERS_DETAIL_INTRUSIVE_FORWARD_LIST_LINKS_HPP

namespace containers::detail::intrusive_forward_list {
    // ── `struct links` Definition ───────────────────────────────────────────
    // The links that a hook of type `Hook` holds. They are kept together in
    // one member so that `next` isn't a name in every type that inherits a
    // hook, where it could clash with one of the type's own.
    template<typename Hook>
    struct links {
        // ── Fields ──────────────────────────────────────────────────────────
        // Null in the last hook of a list. A hook that is in no list points
        // to itself, so that the two can be told apart.
        Hook* next;
    };
} // namespace containers::detail::intrusive_forward_list

#endif // #ifndef CONTAINERS_DETAIL_INTRUSIVE_FORWARD_LIST_LINKS_HPP
