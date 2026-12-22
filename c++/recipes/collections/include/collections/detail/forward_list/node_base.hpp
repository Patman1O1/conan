#ifndef COLLECTIONS_DETAIL_FORWARD_LIST_NODE_BASE_HPP
#define COLLECTIONS_DETAIL_FORWARD_LIST_NODE_BASE_HPP

// ISO C++ Includes
#include <utility>

namespace collections::detail::forward_list {
    // ── `struct node_base` Definition ───────────────────────────────────────
    struct node_base {
        // ── Fields ──────────────────────────────────────────────────────────
        struct node_base* next;

        // ── Constructors ────────────────────────────────────────────────────
        constexpr node_base() noexcept : next(nullptr) {}

        explicit constexpr node_base(
            struct node_base* const next
        ) noexcept : next(next) {}

        constexpr node_base(const struct node_base&) noexcept = default;

        constexpr node_base(
            struct node_base&& other
        ) noexcept : next(std::exchange(other.next, nullptr)) {}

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
} // namespace collections::detail::forward_list

#endif // #ifndef COLLECTIONS_DETAIL_FORWARD_LIST_NODE_BASE_HPP
