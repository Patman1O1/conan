#ifndef CONTAINERS_DETAIL_B_PLUS_TREE_POSITION_HPP
#define CONTAINERS_DETAIL_B_PLUS_TREE_POSITION_HPP

// ISO C Includes
#include <cstddef>

// Local Includes
#include "containers/detail/b_plus_tree/leaf_node.hpp"

namespace containers::detail::b_plus_tree {
    // ── `struct position` Definition ────────────────────────────────────────
    // A place in a tree's leaves. The end of a leaf is a place to insert, but
    // the element after it is the first of the next leaf, which has a
    // position of its own. Iterators only use that one, so that equal
    // iterators have equal positions. The end of the last leaf is the end of
    // the tree. An empty tree has no leaves, so its end is a null position.
    template<typename T>
    struct position {
        // ── Fields ──────────────────────────────────────────────────────────
        struct leaf_node<T>* leaf = nullptr;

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
            return this->leaf != nullptr && this->index < this->leaf->count;
        }

        // The element here, which must exist.
        [[nodiscard]]
        constexpr auto value() const noexcept -> T& {
            return this->leaf->value(this->index);
        }

        // The position to use in an iterator, which is the start of the next
        // leaf if this is the end of one that isn't the last.
        [[nodiscard]]
        constexpr auto normalized() const noexcept -> struct position {
            if (
                this->leaf != nullptr &&
                this->index == this->leaf->count &&
                this->leaf->next != nullptr
            ) {
                return {this->leaf->next, 0};
            }
            return *this;
        }

        // The position after this one, or this one if it is the tree's end.
        [[nodiscard]]
        constexpr auto next() const noexcept -> struct position {
            if (!this->has_value()) {
                return *this;
            }
            return position{this->leaf, this->index + 1}.normalized();
        }

        // Whether this is the first position in the tree.
        [[nodiscard]]
        constexpr auto is_first() const noexcept -> bool {
            return this->index == 0 && (
                this->leaf == nullptr || this->leaf->previous == nullptr
            );
        }

        // The position before this one, or this one if it is the first.
        [[nodiscard]]
        constexpr auto previous() const noexcept -> struct position {
            if (this->is_first()) {
                return *this;
            }

            if (this->index == 0) {
                return {this->leaf->previous, this->leaf->previous->count - 1};
            }
            return {this->leaf, this->index - 1};
        }
    };
} // namespace containers::detail::b_plus_tree

#endif // #ifndef CONTAINERS_DETAIL_B_PLUS_TREE_POSITION_HPP
