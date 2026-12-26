#ifndef CONTAINERS_DETAIL_LIST_ITERATOR_HPP
#define CONTAINERS_DETAIL_LIST_ITERATOR_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <functional>
#include <iterator>
#include <optional>
#include <memory>
#include <stdexcept>
#include <utility>

// Local Includes
#include "containers/detail/list/node.hpp"
#include "containers/detail/list/node_base.hpp"

namespace containers {
    // ── `class list` Forward Declaration ────────────────────────────────────
    template<typename, typename>
    class list;
} // namespace containers

namespace containers::detail::list {
    // ── `class const_iterator` Forward Declaration ──────────────────────────
    template<typename, typename>
    class const_iterator;

    // ── `class iterator` Definition ─────────────────────────────────────────
    template<typename T, typename Allocator = std::allocator<T>>
    class iterator {
    public:
        // ── Type Aliases (Public) ───────────────────────────────────────────
        
    private:
        // ── Friends ─────────────────────────────────────────────────────────
        
        // ── Fields ──────────────────────────────────────────────────────────

        // ── Constructor (Private) ───────────────────────────────────────────
        
    public:
        // ── Constructor (Public) ────────────────────────────────────────────
        
        // ── Destructor ──────────────────────────────────────────────────────

        // ── Operators ───────────────────────────────────────────────────────
        
        // ── Methods ─────────────────────────────────────────────────────────
    };
} // namespace containers::detail::list

#endif // #ifndef CONTAINERS_DETAIL_LIST_ITERATOR_HPP
