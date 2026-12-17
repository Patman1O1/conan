#ifndef COLLECTIONS_DETAIL_BTREE_CONCEPTS_HPP
#define COLLECTIONS_DETAIL_BTREE_CONCEPTS_HPP

// ISO C Includes
#include <cstddef>

namespace collections::detail::btree {
    // ── Concepts ────────────────────────────────────────────────────────────
    template<typename Compare>
    concept transparent = requires { typename Compare::is_transparent; };

    template<typename Alloc>
    concept allocator_like = requires(Alloc& alloc, std::size_t n) {
        typename Alloc::value_type;
        alloc.deallocate(alloc.allocate(n), n);
    };
} // namespace collections::detail::btree

#endif // #ifndef COLLECTIONS_DETAIL_BTREE_CONCEPTS_HPP
