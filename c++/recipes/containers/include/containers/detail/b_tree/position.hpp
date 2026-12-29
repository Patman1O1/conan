#ifndef CONTAINERS_DETAIL_B_TREE_POSITION_HPP
#define CONTAINERS_DETAIL_B_TREE_POSITION_HPP

// ISO C Includes
#include <cstddef>

// Local Includes
#include "containers/detail/b_tree/branch_node.hpp"
#include "containers/detail/b_tree/node.hpp"

namespace containers::detail::b_tree {
    // ── `struct position` Definition ────────────────────────────────────────
    // A place in a tree's nodes. The end of a leaf is a place to insert, but
    // the element after it is in a branch above, and has a position of its
    // own. Iterators only use that one, so that equal iterators have equal
    // positions. The end of the last leaf is the end of the tree. An empty
    // tree has no nodes, so its end is a null position.
    template<typename T>
    struct position {
        // ── Fields ──────────────────────────────────────────────────────────
        struct node<T>* node = nullptr;

        std::size_t index = 0;

        // ── Operators ───────────────────────────────────────────────────────
        [[nodiscard]]
        friend constexpr auto operator==(
            const struct position&,
            const struct position&
        ) noexcept -> bool = default;

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto has_value() const noexcept -> bool {
            return this->node != nullptr && this->index < this->node->count;
        }

        // The element here, which must exist.
        [[nodiscard]]
        constexpr auto value() const noexcept -> T& {
            return this->node->value(this->index);
        }

        // The position to use in an iterator. If this is the end of a leaf,
        // that is the first element after it in the branches above, unless
        // there is none because this is the last leaf.
        [[nodiscard]]
        constexpr auto normalized() const noexcept -> struct position {
            if (this->node == nullptr || this->index < this->node->count) {
                return *this;
            }

            const auto* below = this->node;
            auto* above = below->parent;
            while (above != nullptr && above->child(above->count) == below) {
                below = above;
                above = above->parent;
            }
            if (above == nullptr) {
                return *this;
            }
            return {above, above->index_of(below)};
        }

        // The position after this one, or this one if it is the tree's end.
        [[nodiscard]]
        constexpr auto next() const noexcept -> struct position {
            if (!this->has_value()) {
                return *this;
            }

            if (this->node->is_leaf) {
                return position{this->node, this->index + 1}.normalized();
            }

            // The first element under the child after this element.
            auto* below = as_branch(this->node)->child(this->index + 1);
            while (!below->is_leaf) {
                below = as_branch(below)->child(0);
            }
            return {below, 0};
        }

        // The position before this one, or this one if it is the first.
        [[nodiscard]]
        constexpr auto previous() const noexcept -> struct position {
            if (this->node == nullptr) {
                return *this;
            }

            if (!this->node->is_leaf) {
                // The last element under the child before this element.
                auto* below = as_branch(this->node)->child(this->index);
                while (!below->is_leaf) {
                    below = as_branch(below)->child(below->count);
                }
                return {below, below->count - 1};
            }

            if (this->index > 0) {
                return {this->node, this->index - 1};
            }

            // The last element before this leaf in the branches above.
            const auto* below = this->node;
            auto* above = below->parent;
            while (above != nullptr && above->child(0) == below) {
                below = above;
                above = above->parent;
            }
            if (above == nullptr) {
                return *this;
            }
            return {above, above->index_of(below) - 1};
        }
    };
} // namespace containers::detail::b_tree

#endif // #ifndef CONTAINERS_DETAIL_B_TREE_POSITION_HPP
