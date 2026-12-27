#ifndef CONTAINERS_DETAIL_CIRCULAR_INPLACE_VECTOR_SLOT_HPP
#define CONTAINERS_DETAIL_CIRCULAR_INPLACE_VECTOR_SLOT_HPP

// ISO C Includes

// ISO C++ Includes
#include <memory>
#include <type_traits>
#include <utility>

// Local Includes

namespace containers::detail::circular_inplace_vector {
    // ── `union slot` Definition ─────────────────────────────────────────────
    // Room for one `T`, which may or may not be there. It has the size and
    // alignment of a `T`. The slot doesn't know whether it holds a value, so
    // its owner must destroy the value before the slot goes away.
    //
    // A `T[N]` with only some elements alive can't be used in a constant
    // expression by current compilers, but an array of these can.
    template<typename T>
    union slot {
        // ── `struct empty` Definition ───────────────────────────────────────
        struct empty {};

        // ── Fields ──────────────────────────────────────────────────────────
        // Active while there is no value, but only in constant expressions,
        // where GCC needs every union to have an active member.
        struct empty none;

        T value;

        // ── Constructors ────────────────────────────────────────────────────
        constexpr slot() noexcept {
            if consteval {
                std::construct_at(std::addressof(this->none));
            }
        }

        // These are trivial if `T`'s are, and otherwise deleted.
        slot(const slot&) = default;

        slot(slot&&) = default;

        // ── Destructor ──────────────────────────────────────────────────────
        ~slot() requires std::is_trivially_destructible_v<T> = default;

        constexpr ~slot() {}

        // ── Operators ───────────────────────────────────────────────────────
        auto operator=(const slot&) -> slot& = default;

        auto operator=(slot&&) -> slot& = default;

        // ── Methods ─────────────────────────────────────────────────────────
        // Only an empty slot may be given a value.
        template<typename... Args>
        constexpr auto construct(Args&&... args) -> T& {
            return *std::construct_at(
                std::addressof(this->value),
                std::forward<Args>(args)...
            );
        }

        // Only a slot with a value may be emptied.
        constexpr void destroy() noexcept {
            std::destroy_at(std::addressof(this->value));
            if consteval {
                std::construct_at(std::addressof(this->none));
            }
        }
    };
} // namespace containers::detail::circular_inplace_vector

#endif // #ifndef CONTAINERS_DETAIL_CIRCULAR_INPLACE_VECTOR_SLOT_HPP
