#ifndef CONTAINERS_DETAIL_B_TREE_BRANCH_NODE_HPP
#define CONTAINERS_DETAIL_B_TREE_BRANCH_NODE_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <memory>

// Local Includes
#include "containers/detail/b_tree/node.hpp"

namespace containers::detail::b_tree {
    // ── `struct branch_node` Definition ─────────────────────────────────────
    // A node with one more child than it has elements. Every element under
    // `child(i)` is ordered before `value(i)`, and every element under
    // `child(i + 1)` is ordered after it.
    template<typename T>
    struct branch_node : public node<T> {
        // ── Type Aliases ────────────────────────────────────────────────────
        using node_type = struct node<T>;

        // ── Fields ──────────────────────────────────────────────────────────
        node_type* children[node_type::capacity + 1];

        // ── Constructors ────────────────────────────────────────────────────
        constexpr branch_node() noexcept : node_type(false) {}

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto child(
            const std::size_t index
        ) const noexcept -> node_type* {
            return this->children[index];
        }

        // Where `child`, which must be a child of this node, is.
        [[nodiscard]]
        constexpr auto index_of(
            const node_type* const child
        ) const noexcept -> std::size_t {
            std::size_t index = 0;
            while (this->children[index] != child) {
                ++index;
            }
            return index;
        }

        constexpr void set_child(
            const std::size_t index,
            node_type* const child
        ) noexcept {
            this->children[index] = child;

            // With plain `this`, GCC 14 can't free the node at compile time.
            child->parent = std::addressof(*this);
        }

        // Adds a child at `index`. This and `erase_child` go by the count
        // from before the element that goes with the child is added or
        // removed, and leave it for the caller to correct.
        constexpr void insert_child(
            const std::size_t index,
            node_type* const child
        ) noexcept {
            for (std::size_t i = this->count + 1; i > index; --i) {
                this->children[i] = this->children[i - 1];
            }
            this->set_child(index, child);
        }

        // Forgets the child at `index`, without freeing it.
        constexpr void erase_child(const std::size_t index) noexcept {
            for (std::size_t i = index; i < this->count; ++i) {
                this->children[i] = this->children[i + 1];
            }
        }
    };

    // ── Functions ───────────────────────────────────────────────────────────
    // The whole of a node that isn't a leaf.
    template<typename T>
    [[nodiscard]]
    constexpr auto as_branch(
        struct node<T>* const base
    ) noexcept -> struct branch_node<T>* {
        return static_cast<struct branch_node<T>*>(base);
    }
} // namespace containers::detail::b_tree

#endif // #ifndef CONTAINERS_DETAIL_B_TREE_BRANCH_NODE_HPP
