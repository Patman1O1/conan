#ifndef COLLECTIONS_RBTREE_HPP
#define COLLECTIONS_RBTREE_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <functional>
#include <memory>

// Local Includes

namespace collections {
    template<typename T, typename Compare = std::less<T>, typename Allocator = std::allocator<T>>
    class rbtree {
    public:
    // ── Type Aliases ────────────────────────────────────────────────────────
        using value_type = T;

        using size_type = std::size_t;

        using compare_type = Compare;

        using allocator_type = Allocator;
        
        using allocator_traits = std::allocator_traits<allocator_type>;
    };
} // namespace collections

#endif // #ifndef COLLECTIONS_RBTREE_HPP
