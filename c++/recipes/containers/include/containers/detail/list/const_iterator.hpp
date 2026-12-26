#ifndef CONTAINERS_DETAIL_LIST_CONST_ITERATOR_HPP
#define CONTAINERS_DETAIL_LIST_CONST_ITERATOR_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <stdexcept>

// Local Includes
#include "containers/detail/list/iterator.hpp"
#include "containers/detail/list/node.hpp"
#include "containers/detail/list/node_base.hpp"

namespace containers {
    // ── `class list` Forward Declaration ────────────────────────────────────
    template<typename, typename>
    class list;
} // namespace containers

namespace containers::detail::list {
    // ── `class const_iterator` Definition ───────────────────────────────────
    template<typename T, typename Allocator = std::allocator<T>>
    class const_iterator {
    public:
        // ── Type Aliases (Public) ───────────────────────────────────────────
        
    private:
        // ── Friends ─────────────────────────────────────────────────────────

        // ── Fields ──────────────────────────────────────────────────────────

        // ── Constructor (Private) ───────────────────────────────────────────
        
    public:
        // ── Constructors (Public) ───────────────────────────────────────────
        
        // ── Operators ───────────────────────────────────────────────────────
        
        // ── Methods ─────────────────────────────────────────────────────────
    };
} // namespace containers::detail::list

#endif // #ifndef CONTAINERS_DETAIL_LIST_CONST_ITERATOR_HPP
