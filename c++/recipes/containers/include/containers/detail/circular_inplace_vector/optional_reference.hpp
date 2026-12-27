#ifndef CONTAINERS_DETAIL_CIRCULAR_INPLACE_VECTOR_OPTIONAL_REFERENCE_HPP
#define CONTAINERS_DETAIL_CIRCULAR_INPLACE_VECTOR_OPTIONAL_REFERENCE_HPP

// ISO C Includes

// ISO C++ Includes
#include <concepts>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>

// Local Includes

namespace containers::detail::circular_inplace_vector {
#if defined(__cpp_lib_optional) && __cpp_lib_optional >= 202506L
    // ── Type Aliases ────────────────────────────────────────────────────────
    template<typename T>
    using optional_reference = std::optional<T&>;
#else
    // ── `class optional_reference` Definition ───────────────────────────────
    // Stands in for C++26's `std::optional<T&>` where the standard library
    // doesn't have it yet. It has only part of that interface, so code that
    // works with this also works with the real one.
    template<typename T>
    class optional_reference {
    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

    private:
        // ── Fields ──────────────────────────────────────────────────────────
        // Null when there is no reference.
        T* pointer = nullptr;

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr optional_reference() noexcept = default;

        constexpr optional_reference(std::nullopt_t) noexcept {}

        constexpr optional_reference(T& value) noexcept
            : pointer(std::addressof(value)) {}

        // ── Operators ───────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr explicit operator bool() const noexcept {
            return this->pointer != nullptr;
        }

        // Only an optional with a reference may be dereferenced.
        [[nodiscard]]
        constexpr auto operator*() const noexcept -> T& {
            return *this->pointer;
        }

        [[nodiscard]]
        constexpr auto operator->() const noexcept -> T* {
            return this->pointer;
        }

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto has_value() const noexcept -> bool {
            return this->pointer != nullptr;
        }

        [[nodiscard]]
        constexpr auto value() const -> T& {
            if (this->pointer == nullptr) [[unlikely]] {
                throw std::bad_optional_access();
            }
            return *this->pointer;
        }

        template<typename U = std::remove_cv_t<T>>
        requires (
            std::copy_constructible<std::remove_cv_t<T>> &&
            std::convertible_to<U, std::remove_cv_t<T>>
        )
        [[nodiscard]]
        constexpr auto value_or(U&& other) const -> std::remove_cv_t<T> {
            if (this->pointer == nullptr) {
                return static_cast<std::remove_cv_t<T>>(
                    std::forward<U>(other)
                );
            }
            return *this->pointer;
        }

        constexpr void reset() noexcept { this->pointer = nullptr; }

        // ── Friend Functions ────────────────────────────────────────────────
        [[nodiscard]]
        friend constexpr auto operator==(
            const optional_reference& lhs,
            std::nullopt_t
        ) noexcept -> bool {
            return lhs.pointer == nullptr;
        }
    };
#endif
} // namespace containers::detail::circular_inplace_vector

#endif // #ifndef CONTAINERS_DETAIL_CIRCULAR_INPLACE_VECTOR_OPTIONAL_REFERENCE_HPP
