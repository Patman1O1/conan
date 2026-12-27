#ifndef CONTAINERS_DETAIL_MAP_NODE_HPP
#define CONTAINERS_DETAIL_MAP_NODE_HPP

// ISO C++ Includes
#include <type_traits>
#include <utility>

// Local Includes
#include "containers/detail/map/node_base.hpp"

namespace containers::detail::map {
    // ── `struct deferred_value_t` Definition ────────────────────────────────
    // Asks for a `node` whose value isn't constructed yet.
    struct deferred_value_t {
        // ── Constructors ────────────────────────────────────────────────────
        explicit constexpr deferred_value_t() noexcept = default;
    };

    // ── Constants ───────────────────────────────────────────────────────────
    inline constexpr deferred_value_t deferred_value{};

    // ── `struct node` Definition ────────────────────────────────────────────
    // The value is in a union so that a map can construct and destroy it with
    // its allocator, separately from the node. Every other use constructs the
    // value with the node, and destroys it with the node.
    //
    // A map's elements have const keys, and other nodes link to this one, so
    // a node can't be copied or moved.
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
        // Leaves `value` unconstructed. Whoever makes such a node must
        // construct its value before using it. If the value is destroyed
        // separately, the node must be freed without running its destructor.
        explicit constexpr node(const deferred_value_t) noexcept {}

        template<typename... Args>
        requires std::is_constructible_v<value_type, Args...>
        explicit constexpr node(
            const std::in_place_t,
            Args&&... args
        ) noexcept(
            std::is_nothrow_constructible_v<value_type, Args...>
        ) : value(std::forward<Args>(args)...) {}

        constexpr node(const struct node&) = delete;

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~node() noexcept(
            std::is_nothrow_destructible_v<value_type>
        ) requires std::is_trivially_destructible_v<value_type> = default;

        constexpr ~node() noexcept(
            std::is_nothrow_destructible_v<value_type>
        ) { this->value.~value_type(); }

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const struct node&
        ) -> struct node& = delete;
    };
} // namespace containers::detail::map

#endif // #ifndef CONTAINERS_DETAIL_MAP_NODE_HPP
