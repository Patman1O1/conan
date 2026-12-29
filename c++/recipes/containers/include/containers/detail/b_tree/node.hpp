#ifndef CONTAINERS_DETAIL_B_TREE_NODE_HPP
#define CONTAINERS_DETAIL_B_TREE_NODE_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>

// Local Includes
#include "containers/detail/b_tree/slot.hpp"

namespace containers::detail::b_tree {
    // ── Constants ───────────────────────────────────────────────────────────
    // About how many bytes a leaf takes up. Larger nodes make a shorter tree,
    // but take longer to insert into and erase from.
    inline constexpr std::size_t node_size = 512;

    // The least that any node has room for. With less, a full node couldn't
    // be split around one of its elements into two that aren't empty.
    inline constexpr std::size_t least_capacity = 3;

    // ── `struct branch_node` Forward Declaration ────────────────────────────
    template<typename T>
    struct branch_node;

    // ── `struct node` Definition ────────────────────────────────────────────
    // Holds elements, in order, in its first `count` slots. This is a leaf,
    // unless it is the base of a `branch_node`, which also has children. All
    // leaves are at the same depth.
    //
    // The tree constructs and destroys the elements with its allocator, so
    // this does neither.
    template<typename T>
    struct node {
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        using reference = value_type&;

        // ── Constants ───────────────────────────────────────────────────────
        // The most elements in any node: as many as fit in `node_size` bytes
        // after the other fields, which take up three words.
        static constexpr std::size_t capacity = std::max(
            (node_size - 3 * sizeof(void*)) / sizeof(value_type),
            least_capacity
        );

        // The fewest elements in any node but the root. A node with this many
        // still has room for everything in one that is an element short of
        // it, and for the element between the two.
        static constexpr std::size_t least_count = (capacity - 1) / 2;

        // ── Fields ──────────────────────────────────────────────────────────
        // The node that has this one as a child, or null if this is the root.
        struct branch_node<value_type>* parent;

        // How many elements this node holds.
        std::size_t count;

        bool is_leaf;

        union slot<value_type> slots[capacity];

        // ── Constructors ────────────────────────────────────────────────────
        constexpr node() noexcept : node(true) {}

        explicit constexpr node(
            const bool is_leaf
        ) noexcept : parent(nullptr), count(0), is_leaf(is_leaf) {}

        // Other nodes point to this one, so it must stay in place.
        node(const struct node&) = delete;

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~node() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        auto operator=(const struct node&) -> struct node& = delete;

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto has_parent() const noexcept -> bool {
            return this->parent != nullptr;
        }

        [[nodiscard]]
        constexpr auto is_full() const noexcept -> bool {
            return this->count == capacity;
        }

        [[nodiscard]]
        constexpr auto value(const std::size_t index) noexcept -> reference {
            return this->slots[index].value;
        }
    };
} // namespace containers::detail::b_tree

#endif // #ifndef CONTAINERS_DETAIL_B_TREE_NODE_HPP
