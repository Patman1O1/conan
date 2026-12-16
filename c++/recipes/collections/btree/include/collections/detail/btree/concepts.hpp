#ifndef COLLECTIONS_DETAIL_BTREE_CONCEPTS_HPP
#define COLLECTIONS_DETAIL_BTREE_CONCEPTS_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes

// Local Includes

namespace collections::detail::btree {
    // ── Concepts ────────────────────────────────────────────────────────────
    // Whether `Compare` can compare elements with values of other types,
    // which turns on the lookup overloads that take any type.
    template<typename Compare>
    concept transparent = requires { typename Compare::is_transparent; };

    // Whether `Alloc` looks like an allocator. The deduction guides use this
    // to tell a comparator from an allocator.
    template<typename Alloc>
    concept allocator_like = requires(Alloc& alloc, std::size_t n) {
        typename Alloc::value_type;
        alloc.deallocate(alloc.allocate(n), n);
    };
} // namespace collections::detail::btree

#endif // #ifndef COLLECTIONS_DETAIL_BTREE_CONCEPTS_HPP
