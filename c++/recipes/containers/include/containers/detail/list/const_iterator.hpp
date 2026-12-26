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
        using value_type = T;

        using difference_type = std::ptrdiff_t;

        using allocator_type = Allocator;

        using ator_traits = std::allocator_traits<allocator_type>;

        using reference = const value_type&;

        using pointer = typename ator_traits::const_pointer;

    private:
        // ── Friends ─────────────────────────────────────────────────────────
        friend class containers::list<value_type, allocator_type>;

        // ── Fields ──────────────────────────────────────────────────────────

        // ── Constructor (Private) ───────────────────────────────────────────
        
    public:
        // ── Constructors (Public) ───────────────────────────────────────────
        
        // ── Operators ───────────────────────────────────────────────────────
        
        // ── Methods ─────────────────────────────────────────────────────────
    };
} // namespace containers::detail::list

#endif // #ifndef CONTAINERS_DETAIL_LIST_CONST_ITERATOR_HPP
