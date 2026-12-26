#ifndef CONTAINERS_DETAIL_LIST_NODE_HPP
#define CONTAINERS_DETAIL_LIST_NODE_HPP

// ISO C++ Includes
#include <type_traits>
#include <utility>

// Local Includes
#include "containers/detail/list/node_base.hpp"

namespace containers::detail::list {
    // ── `struct node` Definition ────────────────────────────────────────────
    template<typename T>
    struct node : public node_base {
        // ── Type Aliases ────────────────────────────────────────────────────

        // ── Fields ──────────────────────────────────────────────────────────

        // ── Constructors ────────────────────────────────────────────────────
        
        // ── Destructor ──────────────────────────────────────────────────────
        
        // ── Operators ───────────────────────────────────────────────────────
    };
} // namespace containers::detail::list

#endif // #ifndef CONTAINERS_DETAIL_LIST_NODE_HPP
