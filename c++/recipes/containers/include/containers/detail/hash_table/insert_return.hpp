#ifndef CONTAINERS_DETAIL_HASH_TABLE_INSERT_RETURN_HPP
#define CONTAINERS_DETAIL_HASH_TABLE_INSERT_RETURN_HPP

namespace containers::detail::hash_table {
    // ── `struct insert_return` Definition ───────────────────────────────────
    // What inserting a node handle returns: the standard's
    // insert-return-type.
    template<typename Iterator, typename NodeHandle>
    struct insert_return {
        // ── Fields ──────────────────────────────────────────────────────────
        // The element inserted, or the equivalent one already there.
        Iterator position;

        bool inserted;

        // The node passed in, if it wasn't inserted.
        NodeHandle node;
    };
} // namespace containers::detail::hash_table

#endif // #ifndef CONTAINERS_DETAIL_HASH_TABLE_INSERT_RETURN_HPP
