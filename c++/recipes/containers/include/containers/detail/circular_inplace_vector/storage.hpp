#ifndef CONTAINERS_DETAIL_CIRCULAR_INPLACE_VECTOR_STORAGE_HPP
#define CONTAINERS_DETAIL_CIRCULAR_INPLACE_VECTOR_STORAGE_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <memory>
#include <utility>

// Local Includes
#include "containers/detail/circular_inplace_vector/slot.hpp"

namespace containers::detail::circular_inplace_vector {
    // ── `class storage` Definition ──────────────────────────────────────────
    // A ring of `N` slots, with the position of element 0 and the number of
    // elements. Positions are logical: they count from element 0, wrapping
    // from the last slot back to the first.
    //
    // This only does the bookkeeping. Its owner says when elements are made
    // and destroyed, and must destroy them all before the storage goes away.
    template<typename T, std::size_t N>
    class storage {
    private:
        // ── Fields ──────────────────────────────────────────────────────────
        slot<T> slots[N];

        // The slot holding element 0. Always less than `N`.
        std::size_t offset = 0;

        std::size_t count = 0;

        // ── Methods (Private) ───────────────────────────────────────────────
        // The slot at position `pos`, which must be at most `N`.
        // `offset + pos` is then less than `2 * N`, so subtracting `N` once
        // wraps it.
        [[nodiscard]]
        constexpr auto index(
            const std::size_t pos
        ) const noexcept -> std::size_t {
            const std::size_t i = this->offset + pos;
            return i >= N ? i - N : i;
        }

    public:
        // ── Methods (Public) ────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto buffer() noexcept -> slot<T>* { return this->slots; }

        [[nodiscard]]
        constexpr auto buffer() const noexcept -> const slot<T>* {
            return this->slots;
        }

        [[nodiscard]]
        constexpr auto start() const noexcept -> std::size_t {
            return this->offset;
        }

        [[nodiscard]]
        constexpr auto size() const noexcept -> std::size_t {
            return this->count;
        }

        // Only records the new size. The caller must already have made or
        // destroyed the elements.
        constexpr void set_size(const std::size_t n) noexcept {
            this->count = n;
        }

        // Makes position `k` position 0. `k` must be at most `N`.
        constexpr void advance(const std::size_t k) noexcept {
            this->offset = this->index(k);
        }

        // Only a position with an element may be read.
        [[nodiscard]]
        constexpr auto at(const std::size_t pos) noexcept -> T& {
            return this->slots[this->index(pos)].value;
        }

        [[nodiscard]]
        constexpr auto at(const std::size_t pos) const noexcept -> const T& {
            return this->slots[this->index(pos)].value;
        }

        template<typename... Args>
        constexpr auto construct(const std::size_t pos, Args&&... args) -> T& {
            return this->slots[this->index(pos)].construct(
                std::forward<Args>(args)...
            );
        }

        constexpr void destroy(const std::size_t pos) noexcept {
            this->slots[this->index(pos)].destroy();
        }
    };

    // Holds nothing, and is an empty class. It never has an element, so the
    // methods that need one must not be called.
    template<typename T>
    class storage<T, 0> {
    public:
        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto buffer() noexcept -> slot<T>* { return nullptr; }

        [[nodiscard]]
        constexpr auto buffer() const noexcept -> const slot<T>* {
            return nullptr;
        }

        [[nodiscard]]
        constexpr auto start() const noexcept -> std::size_t { return 0; }

        [[nodiscard]]
        constexpr auto size() const noexcept -> std::size_t { return 0; }

        constexpr void set_size(std::size_t) noexcept {}

        constexpr void advance(std::size_t) noexcept {}

        [[nodiscard]]
        constexpr auto at(std::size_t) noexcept -> T& { std::unreachable(); }

        [[nodiscard]]
        constexpr auto at(std::size_t) const noexcept -> const T& {
            std::unreachable();
        }

        template<typename... Args>
        constexpr auto construct(std::size_t, Args&&...) -> T& {
            std::unreachable();
        }

        constexpr void destroy(std::size_t) noexcept { std::unreachable(); }
    };
} // namespace containers::detail::circular_inplace_vector

#endif // #ifndef CONTAINERS_DETAIL_CIRCULAR_INPLACE_VECTOR_STORAGE_HPP
