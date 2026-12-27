#ifndef CONTAINERS_DETAIL_B_PLUS_TREE_SEPARATOR_HPP
#define CONTAINERS_DETAIL_B_PLUS_TREE_SEPARATOR_HPP

// ISO C++ Includes
#include <type_traits>

// Local Includes
#include "containers/detail/b_plus_tree/leaf_node.hpp"

namespace containers::detail::b_plus_tree {
    // ── Constants ───────────────────────────────────────────────────────────
    // Whether a `separator` holds a copy of its key.
    template<typename T>
    inline constexpr bool copies_key =
        std::is_trivially_copyable_v<T> &&
        std::is_copy_constructible_v<T> &&
        std::is_copy_assignable_v<T> &&
        sizeof(T) <= 2 * sizeof(void*);

    // ── `class separator` Definition ────────────────────────────────────────
    // The key that a branch compares with to choose between two children: the
    // first element of the leaf it is made from.
    //
    // This one refers to the leaf, and reads the element from there. That
    // works for keys that are large or can't be copied, and making one never
    // throws.
    template<typename T, bool = copies_key<T>>
    class separator {
    private:
        // ── Fields ──────────────────────────────────────────────────────────
        struct leaf_node<T>* leaf_;

    public:
        // ── Constructors ────────────────────────────────────────────────────
        explicit constexpr separator(
            struct leaf_node<T>* const leaf
        ) noexcept : leaf_(leaf) {}

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto key() const noexcept -> const T& {
            return this->leaf_->value(0);
        }
    };

    // ── `class separator` Specialization ────────────────────────────────────
    // Holds a copy of the element, so that searching a branch needn't visit
    // any leaves. It must be made again when the leaf's first element changes.
    template<typename T>
    class separator<T, true> {
    private:
        // ── Fields ──────────────────────────────────────────────────────────
        T key_;

    public:
        // ── Constructors ────────────────────────────────────────────────────
        explicit constexpr separator(
            struct leaf_node<T>* const leaf
        ) noexcept : key_(leaf->value(0)) {}

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto key() const noexcept -> const T& { return this->key_; }
    };
} // namespace containers::detail::b_plus_tree

#endif // #ifndef CONTAINERS_DETAIL_B_PLUS_TREE_SEPARATOR_HPP
