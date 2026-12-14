#ifndef COLLECTIONS_DETAIL_BTREE_INSERT_RETURN_TYPE_HPP
#define COLLECTIONS_DETAIL_BTREE_INSERT_RETURN_TYPE_HPP

// ISO C Includes

// ISO C++ Includes

// Local Includes

namespace collections::detail::btree {
    // ── `struct insert_return_type` Definition ──────────────────────────────
    // What inserting a node handle gives back: where the element is, whether
    // the node went in, and the node itself if it didn't.
    template<typename Iterator, typename NodeType>
    struct insert_return_type {
        // ── Fields ──────────────────────────────────────────────────────────
        Iterator position;

        bool inserted;

        NodeType node;
    };
} // namespace collections::detail::btree

#endif // #ifndef COLLECTIONS_DETAIL_BTREE_INSERT_RETURN_TYPE_HPP
