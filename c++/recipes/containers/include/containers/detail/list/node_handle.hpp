#ifndef CONTAINERS_DETAIL_LIST_NODE_HANDLE_HPP
#define CONTAINERS_DETAIL_LIST_NODE_HANDLE_HPP

// ISO C++ Includes
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>

// Local Includes
#include "containers/detail/list/node.hpp"

namespace containers {
    template<typename, typename>
    class list;
} // namespace containers

namespace containers::detail::list {
    // ── `struct node_handle` Definition ─────────────────────────────────────
    template<typename T, typename Allocator = std::allocator<T>>
    class node_handle {
    public:
        // ── Type Aliases (Public) ───────────────────────────────────────────
       
    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        
        // ── Friends ─────────────────────────────────────────────────────────

        // ── Fields ──────────────────────────────────────────────────────────
        
        // ── Constructors (Private) ──────────────────────────────────────────
        
        // ── Methods (Private) ───────────────────────────────────────────────

    public:
        // ── Constructors ────────────────────────────────────────────────────
        
        // ── Destructor ──────────────────────────────────────────────────────

        // ── Operators ───────────────────────────────────────────────────────
        
        // ── Methods (Public) ────────────────────────────────────────────────
    };
} // namespace containers::detail::list

#endif // #ifndef CONTAINERS_DETAIL_LIST_NODE_HANDLE_HPP
