#ifndef CONTAINERS_DETAIL_B_PLUS_TREE_NODE_BASE_HPP
#define CONTAINERS_DETAIL_B_PLUS_TREE_NODE_BASE_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>

namespace containers::detail::b_plus_tree {
    // ── Constants ───────────────────────────────────────────────────────────
    // About how many bytes a node takes up. Larger nodes make a shorter tree,
    // but take longer to insert into and erase from.
    inline constexpr std::size_t node_size = 512;

    // The least that any node has room for. With less, two nodes that are
    // less than half full might not fit in one.
    inline constexpr std::size_t least_capacity = 4;

    // ── `struct node_base` Definition ───────────────────────────────────────
    // What the two kinds of node have in common. A `leaf_node` holds elements,
    // and a `branch_node` holds other nodes, its children. All leaves are at
    // the same depth.
    struct node_base {
        // ── Fields ──────────────────────────────────────────────────────────
        // The `branch_node` that holds this node, or null if this is the root.
        struct node_base* parent;

        // How many elements or children this node holds.
        std::size_t count;

        bool is_leaf;

        // ── Constructors ────────────────────────────────────────────────────
        explicit constexpr node_base(
            const bool is_leaf
        ) noexcept : parent(nullptr), count(0), is_leaf(is_leaf) {}

        // Other nodes point to this one, so it must stay in place.
        node_base(const struct node_base&) = delete;

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~node_base() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        auto operator=(
            const struct node_base&
        ) -> struct node_base& = delete;

        // ── Static Methods ──────────────────────────────────────────────────
        // How many items of `item_size` bytes fit in a node, after
        // `header_size` bytes of other fields.
        [[nodiscard]]
        static constexpr auto capacity_for(
            const std::size_t header_size,
            const std::size_t item_size
        ) noexcept -> std::size_t {
            return std::max(
                (node_size - header_size) / item_size,
                least_capacity
            );
        }

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto has_parent() const noexcept -> bool {
            return this->parent != nullptr;
        }
    };
} // namespace containers::detail::b_plus_tree

#endif // #ifndef CONTAINERS_DETAIL_B_PLUS_TREE_NODE_BASE_HPP
