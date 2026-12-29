#ifndef CONTAINERS_DETAIL_B_PLUS_TREE_BRANCH_NODE_HPP
#define CONTAINERS_DETAIL_B_PLUS_TREE_BRANCH_NODE_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <memory>

// Local Includes
#include "containers/detail/b_plus_tree/node_base.hpp"
#include "containers/detail/b_plus_tree/separator.hpp"
#include "containers/detail/b_plus_tree/slot.hpp"

namespace containers::detail::b_plus_tree {
    // ── `struct branch_entry` Definition ────────────────────────────────────
    // A child, and the first element under it. Every element under the
    // children before it is ordered before the separator.
    template<typename T>
    struct branch_entry {
        // ── Fields ──────────────────────────────────────────────────────────
        class separator<T> separator;

        struct node_base* child;
    };

    // ── `struct branch_node` Definition ─────────────────────────────────────
    // Holds children, in order, in its first `count` slots. It has no
    // elements of its own, only separators to find them with.
    //
    // The first separator is never compared with, because there is no child
    // before it to choose instead, so it may be out of date.
    template<typename T>
    struct branch_node : public node_base {
        // ── Type Aliases ────────────────────────────────────────────────────
        using entry_type = struct branch_entry<T>;

        // ── Constants ───────────────────────────────────────────────────────
        static constexpr std::size_t capacity = node_base::capacity_for(
            sizeof(struct node_base),
            sizeof(entry_type)
        );

        // The fewest children in any branch but the root, which has at least
        // two.
        static constexpr std::size_t least_count = capacity / 2;

        // ── Fields ──────────────────────────────────────────────────────────
        union slot<entry_type> slots[capacity];

        // ── Constructors ────────────────────────────────────────────────────
        constexpr branch_node() noexcept : node_base(false) {}

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto is_full() const noexcept -> bool {
            return this->count == capacity;
        }

        [[nodiscard]]
        constexpr auto entry(const std::size_t index) noexcept -> entry_type& {
            return this->slots[index].value;
        }

        [[nodiscard]]
        constexpr auto child(
            const std::size_t index
        ) const noexcept -> struct node_base* {
            return this->slots[index].value.child;
        }

        // Where `node`, which must be a child of this one, is.
        [[nodiscard]]
        constexpr auto index_of(
            const struct node_base* const node
        ) const noexcept -> std::size_t {
            std::size_t index = 0;
            while (this->child(index) != node) {
                ++index;
            }
            return index;
        }

        // Adds a child at `index`. This must not be full.
        constexpr void insert(
            const std::size_t index,
            const entry_type added
        ) noexcept {
            for (std::size_t i = this->count; i > index; --i) {
                std::construct_at(
                    std::addressof(this->entry(i)),
                    this->entry(i - 1)
                );
            }
            std::construct_at(std::addressof(this->entry(index)), added);

            // With plain `this`, GCC 14 can't free the node at compile time.
            added.child->parent = std::addressof(*this);
            ++this->count;
        }

        constexpr void push_back(const entry_type added) noexcept {
            this->insert(this->count, added);
        }

        // Forgets the child at `index`, without freeing it.
        constexpr void erase(const std::size_t index) noexcept {
            --this->count;
            for (std::size_t i = index; i < this->count; ++i) {
                this->entry(i) = this->entry(i + 1);
            }
        }
    };
} // namespace containers::detail::b_plus_tree

#endif // #ifndef CONTAINERS_DETAIL_B_PLUS_TREE_BRANCH_NODE_HPP
