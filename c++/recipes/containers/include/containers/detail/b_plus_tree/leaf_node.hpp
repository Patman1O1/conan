#ifndef CONTAINERS_DETAIL_B_PLUS_TREE_LEAF_NODE_HPP
#define CONTAINERS_DETAIL_B_PLUS_TREE_LEAF_NODE_HPP

// ISO C Includes
#include <cstddef>

// Local Includes
#include "containers/detail/b_plus_tree/node_base.hpp"
#include "containers/detail/b_plus_tree/slot.hpp"

namespace containers::detail::b_plus_tree {
    // ── `struct leaf_node` Definition ───────────────────────────────────────
    // Holds elements, in order, in its first `count` slots. The leaves are
    // also linked to each other in order, so that iterating never needs to
    // visit a branch.
    //
    // The tree constructs and destroys the elements with its allocator, so
    // this does neither.
    template<typename T>
    struct leaf_node : public node_base {
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        using reference = value_type&;

        // ── Constants ───────────────────────────────────────────────────────
        static constexpr std::size_t capacity = node_base::capacity_for(
            sizeof(struct node_base) + 2 * sizeof(void*),
            sizeof(value_type)
        );

        // The fewest elements in any leaf but the root.
        static constexpr std::size_t least_count = capacity / 2;

        // ── Fields ──────────────────────────────────────────────────────────
        struct leaf_node* previous;

        struct leaf_node* next;

        union slot<value_type> slots[capacity];

        // ── Constructors ────────────────────────────────────────────────────
        constexpr leaf_node() noexcept : node_base(true),
                                         previous(nullptr),
                                         next(nullptr) {}

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto is_full() const noexcept -> bool {
            return this->count == capacity;
        }

        [[nodiscard]]
        constexpr auto value(const std::size_t index) noexcept -> reference {
            return this->slots[index].value;
        }

        // Links this leaf, which must have no links, in just after `leaf`.
        constexpr void link_after(struct leaf_node* const leaf) noexcept {
            this->previous = leaf;
            this->next = leaf->next;
            if (this->next != nullptr) {
                this->next->previous = this;
            }
            leaf->next = this;
        }

        // Links the leaves on either side of this one to each other instead.
        constexpr void unlink() noexcept {
            if (this->previous != nullptr) {
                this->previous->next = this->next;
            }
            if (this->next != nullptr) {
                this->next->previous = this->previous;
            }
            this->previous = nullptr;
            this->next = nullptr;
        }
    };
} // namespace containers::detail::b_plus_tree

#endif // #ifndef CONTAINERS_DETAIL_B_PLUS_TREE_LEAF_NODE_HPP
