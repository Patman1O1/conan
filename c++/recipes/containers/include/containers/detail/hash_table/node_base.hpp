#ifndef CONTAINERS_DETAIL_HASH_TABLE_NODE_BASE_HPP
#define CONTAINERS_DETAIL_HASH_TABLE_NODE_BASE_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <utility>

namespace containers::detail::hash_table {
    // ── `struct node_base` Definition ───────────────────────────────────────
    // The link of a node. A table also has one `node_base` with no value,
    // which comes before the first element's node.
    //
    // Each node also has the hash of its value, so that moving nodes to other
    // buckets never calls the hash function, and most unequal keys are told
    // apart without comparing them.
    struct node_base {
        // ── Fields ──────────────────────────────────────────────────────────
        struct node_base* next;

        // Unused in the node with no value.
        std::size_t hash;

        // ── Constructors ────────────────────────────────────────────────────
        constexpr node_base() noexcept : next(nullptr), hash(0) {}

        explicit constexpr node_base(
            struct node_base* const next,
            const std::size_t hash = 0
        ) noexcept : next(next), hash(hash) {}

        constexpr node_base(const struct node_base&) noexcept = default;

        constexpr node_base(
            struct node_base&& other
        ) noexcept : next(std::exchange(other.next, nullptr)),
                     hash(std::exchange(other.hash, 0)) {}

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~node_base() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const struct node_base&
        ) noexcept -> struct node_base& = default;

        constexpr auto operator=(
            struct node_base&& other
        ) noexcept -> struct node_base& {
            if (this == &other) [[unlikely]] {
                return *this;
            }

            this->next = std::exchange(other.next, nullptr);
            this->hash = std::exchange(other.hash, 0);
            return *this;
        }

        [[nodiscard]]
        friend constexpr auto operator==(
            const struct node_base&,
            const struct node_base&
        ) noexcept -> bool = default;

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto has_next() const noexcept -> bool {
            return this->next != nullptr;
        }
    };
} // namespace containers::detail::hash_table

#endif // #ifndef CONTAINERS_DETAIL_HASH_TABLE_NODE_BASE_HPP
