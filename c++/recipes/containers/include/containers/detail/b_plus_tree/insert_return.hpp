#ifndef CONTAINERS_DETAIL_B_PLUS_TREE_INSERT_RETURN_HPP
#define CONTAINERS_DETAIL_B_PLUS_TREE_INSERT_RETURN_HPP

namespace containers::detail::b_plus_tree {
    // ── `struct insert_return` Definition ───────────────────────────────────
    // What inserting a node handle returns: the standard's
    // insert-return-type.
    template<typename Iterator, typename NodeHandle>
    struct insert_return {
        // ── Fields ──────────────────────────────────────────────────────────
        // The element inserted, or the equivalent one already there.
        Iterator position;

        bool inserted;

        // The handle passed in, if its element wasn't inserted.
        NodeHandle node;
    };
} // namespace containers::detail::b_plus_tree

#endif // #ifndef CONTAINERS_DETAIL_B_PLUS_TREE_INSERT_RETURN_HPP
