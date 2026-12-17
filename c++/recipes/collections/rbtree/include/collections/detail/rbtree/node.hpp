#ifndef COLLECTIONS_DETAIL_RBTREE_NODE_HPP
#define COLLECTIONS_DETAIL_RBTREE_NODE_HPP

// ISO C++ Includes
#include <utility>

// Local Includes
#include "collections/detail/rbtree/node_base.hpp"

namespace collections::detail::rbtree {
    // ── `struct node`  Definition ───────────────────────────────────────────
    template<typename T>
    struct node : public node_base {
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        // ── Fields ──────────────────────────────────────────────────────────
        value_type value;

        // ── Constructors ────────────────────────────────────────────────────
        template<typename... Args>
        explicit constexpr node(
            const std::in_place_t,
            Args&&... args
        ) : node_base(), value(std::forward<Args>(args)...) {}
    };
} // namespace collections::detail::rbtree

#endif // #ifndef COLLECTIONS_DETAIL_RBTREE_NODE_HPP
