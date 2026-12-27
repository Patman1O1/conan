#ifndef CONTAINERS_DETAIL_CIRCULAR_LIST_NODE_BASE_HPP
#define CONTAINERS_DETAIL_CIRCULAR_LIST_NODE_BASE_HPP

// ISO C++ Includes
#include <utility>

namespace containers::detail::circular_list {
    // ── `struct node_base` Definition ───────────────────────────────────────
    struct node_base {
        // ── Fields ──────────────────────────────────────────────────────────
        struct node_base* prev;

        struct node_base* next;

        // ── Constructors ────────────────────────────────────────────────────
        constexpr node_base() noexcept : prev(nullptr), next(nullptr) {}

        constexpr node_base(
            struct node_base* const prev,
            struct node_base* const next
        ) noexcept : prev(prev), next(next) {}

        constexpr node_base(const struct node_base&) noexcept = default;

        constexpr node_base(
            struct node_base&& other
        ) noexcept : prev(std::exchange(other.prev, nullptr)),
                     next(std::exchange(other.next, nullptr)) {}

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

            this->prev = std::exchange(other.prev, nullptr);
            this->next = std::exchange(other.next, nullptr);
            return *this;
        }

        [[nodiscard]]
        friend constexpr auto operator==(
            const struct node_base&,
            const struct node_base&
        ) noexcept -> bool = default;

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto has_prev() const noexcept -> bool {
            return this->prev != nullptr;
        }

        [[nodiscard]]
        constexpr auto has_next() const noexcept -> bool {
            return this->next != nullptr;
        }
    };
} // namespace containers::detail::circular_list

#endif // #ifndef CONTAINERS_DETAIL_CIRCULAR_LIST_NODE_BASE_HPP
