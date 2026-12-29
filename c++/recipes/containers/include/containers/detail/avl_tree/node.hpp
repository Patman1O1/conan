#ifndef CONTAINERS_DETAIL_AVL_TREE_NODE_HPP
#define CONTAINERS_DETAIL_AVL_TREE_NODE_HPP

// ISO C++ Includes
#include <concepts>
#include <type_traits>
#include <utility>

// Local Includes
#include "containers/detail/avl_tree/node_base.hpp"

namespace containers::detail::avl_tree {
    // ── `struct deferred_value_t` Definition ────────────────────────────────
    // Asks for a `node` whose value isn't constructed yet.
    struct deferred_value_t {
        // ── Constructors ────────────────────────────────────────────────────
        explicit constexpr deferred_value_t() noexcept = default;
    };

    // ── Constants ───────────────────────────────────────────────────────────
    inline constexpr deferred_value_t deferred_value{};

    // ── `struct node` Definition ────────────────────────────────────────────
    // The value is in a union so that a tree can construct and
    // destroy it with its allocator, separately from the node. Every other
    // use constructs the value with the node, and destroys it with the node.
    template<typename T>
    struct node : public node_base {
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        using reference = value_type&;

        using const_reference = const value_type&;

        // ── Fields ──────────────────────────────────────────────────────────
        union {
            value_type value;
        };

        // ── Constructors ────────────────────────────────────────────────────
        constexpr node() noexcept(
            std::is_nothrow_default_constructible_v<value_type>
        ) : value() {}

        // Leaves `value` unconstructed. Whoever makes such a node must
        // construct its value before using it. If the value is destroyed
        // separately, the node must be freed without running its destructor.
        explicit constexpr node(
            const deferred_value_t
        ) noexcept {}

        explicit constexpr node(const_reference value) noexcept(
            std::is_nothrow_copy_constructible_v<value_type>
        ) : value(value) {}

        template<typename... Args>
        requires std::is_constructible_v<value_type, Args...>
        explicit constexpr node(
            const std::in_place_t,
            Args&&... args
        ) noexcept(
            std::is_nothrow_constructible_v<value_type, Args...>
        ) : value(std::forward<Args>(args)...) {}

        constexpr node(
            const_reference value,
            struct node_base* const parent,
            struct node_base* const left,
            struct node_base* const right,
            const int height = 1
        ) noexcept(
            std::is_nothrow_copy_constructible_v<value_type>
        ) : node_base(parent, left, right, height), value(value) {}

        template<typename... Args>
        requires std::is_constructible_v<value_type, Args...>
        explicit constexpr node(
            struct node_base* const parent,
            struct node_base* const left,
            struct node_base* const right,
            const std::in_place_t,
            Args&&... args
        ) noexcept(
            std::is_nothrow_constructible_v<value_type, Args...>
        ) : node_base(parent, left, right),
            value(std::forward<Args>(args)...) {}

        constexpr node(const struct node&) noexcept(
            std::is_nothrow_copy_constructible_v<value_type>
        ) requires std::is_trivially_copy_constructible_v<value_type>
        = default;

        constexpr node(const struct node& other) noexcept(
            std::is_nothrow_copy_constructible_v<value_type>
        ) requires (
            std::is_copy_constructible_v<value_type> &&
            !std::is_trivially_copy_constructible_v<value_type>
        ) : node_base(other), value(other.value) {}

        constexpr node(struct node&& other) noexcept(
            std::is_nothrow_move_constructible_v<value_type>
        ) : node_base(std::move(other)), value(std::move(other.value)) {}

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~node() noexcept(
            std::is_nothrow_destructible_v<value_type>
        ) requires std::is_trivially_destructible_v<value_type> = default;

        constexpr ~node() noexcept(
            std::is_nothrow_destructible_v<value_type>
        ) { this->value.~value_type(); }

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(const struct node&) noexcept(
            std::is_nothrow_copy_assignable_v<value_type>
        ) -> struct node&
        requires std::is_trivially_copy_assignable_v<value_type> = default;

        constexpr auto operator=(const struct node& other) noexcept(
            std::is_nothrow_copy_assignable_v<value_type>
        ) -> struct node&
        requires (
            std::is_copy_assignable_v<value_type> &&
            !std::is_trivially_copy_assignable_v<value_type>
        ) {
            node_base::operator=(other);
            this->value = other.value;

            return *this;
        }

        constexpr auto operator=(struct node&& other) noexcept(
            std::is_nothrow_move_assignable_v<value_type>
        ) -> struct node& {
            if (this == &other) [[unlikely]] {
                return *this;
            }

            node_base::operator=(std::move(other));
            this->value = std::move(other.value);

            return *this;
        }

        [[nodiscard]]
        friend constexpr auto operator==(
            const struct node& lhs,
            const struct node& rhs
        ) noexcept(noexcept(lhs.value == rhs.value)) -> bool
        requires std::equality_comparable<value_type> {
            return lhs.parent == rhs.parent &&
                lhs.left == rhs.left &&
                lhs.right == rhs.right &&
                lhs.height == rhs.height &&
                lhs.value == rhs.value;
        }
    };
} // namespace containers::detail::avl_tree

#endif // #ifndef CONTAINERS_DETAIL_AVL_TREE_NODE_HPP
