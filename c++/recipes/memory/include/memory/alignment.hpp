#ifndef MEMORY_ALIGNMENT_HPP
#define MEMORY_ALIGNMENT_HPP

// ISO C Includes
#include <cassert>
#include <cstddef>

// ISO C++ Includes
#include <bit>
#include <compare>
#include <new>
#include <optional>

namespace memory {
    class alignment {
    private:
        // ── Fields ──────────────────────────────────────────────────────────
        std::size_t val;

        // ── Constructors (Private) ──────────────────────────────────────────
        explicit constexpr alignment(
            const std::size_t val
        ) noexcept : val(val) {}

    public:
        // ── Constructors (Public) ───────────────────────────────────────────
        constexpr alignment() noexcept : val(1) {}

        constexpr alignment(const alignment&) noexcept = default;

        constexpr alignment(alignment&&) noexcept = default;

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~alignment() noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const alignment&
        ) noexcept -> alignment& = default;

        constexpr auto operator=(
            alignment&&
        ) noexcept -> alignment& = default;

        [[nodiscard]]
        explicit constexpr operator std::align_val_t() const noexcept {
            return std::align_val_t{this->val};
        }

        [[nodiscard]]
        explicit constexpr operator std::size_t() const noexcept {
            return this->val;
        }

        [[nodiscard]]
        friend constexpr bool operator==(
            alignment,
            alignment
        ) noexcept = default;

        [[nodiscard]]
        friend constexpr auto operator<=>(
            alignment,
            alignment
        ) noexcept -> std::strong_ordering = default;

        // ── Methods (Static) ────────────────────────────────────────────────
        static constexpr auto construct(
            const std::size_t val
        ) noexcept -> std::optional<alignment> {
            if (!std::has_single_bit(val) || val <= 0) [[unlikely]] {
                return std::nullopt;
            }

            return alignment(val);
        }
        
        static constexpr auto construct(
            const std::align_val_t val
        ) noexcept -> std::optional<alignment> {
            return construct(static_cast<std::size_t>(val));
        }

        // # Safety
        // `val` must be a positive power of two.
        static constexpr auto unchecked_construct(
            const std::size_t val
        ) noexcept -> alignment {
            return alignment(val);
        }

        // # Safety
        // `val` must be a positive power of two.
        static constexpr auto unchecked_construct(
            const std::align_val_t val
        ) noexcept -> alignment {
            return alignment(static_cast<std::size_t>(val));
        }

        template<typename T>
        [[nodiscard]]
        static consteval auto of() noexcept -> alignment {
            return alignment{alignof(T)};
        }

        template<typename T>
        [[nodiscard]]
        static constexpr auto of_val(const T&) noexcept -> alignment {
            return of<T>();
        }

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto value() const noexcept -> std::size_t {
            return this->val;
        }

        [[nodiscard]]
        constexpr auto align_val() const noexcept -> std::align_val_t {
            return std::align_val_t{this->val};
        }

        [[nodiscard]]
        constexpr auto log2() const noexcept -> std::size_t {
            return static_cast<std::size_t>(std::countr_zero(this->val));
        }

        [[nodiscard]]
        constexpr auto mask() const noexcept -> std::size_t {
            return ~(this->val - 1);
        }

    };
} // namespace memory

template<>
struct std::hash<memory::alignment> {
    auto operator()(
        const memory::alignment align
    ) const noexcept -> std::size_t {
        return std::hash<std::size_t>{}(align.value());
    }
};

#endif // #ifndef MEMORY_ALIGNMENT_HPP
