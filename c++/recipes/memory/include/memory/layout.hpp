#ifndef MEMORY_LAYOUT_HPP
#define MEMORY_LAYOUT_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <expected>
#include <limits>
#include <system_error>

// Local Includes
#include <memory/alignment.hpp>
#include <memory/layout_error.hpp>

namespace memory {
    // ── `layout` Definition ─────────────────────────────────────────────────
    class layout {
    private:
        // ── Fields ──────────────────────────────────────────────────────────
        std::size_t sz;
        
        alignment align;

        // ── Constructors (Private) ──────────────────────────────────────────
        constexpr layout(
            const std::size_t size,
            const alignment align
        ) noexcept : sz(size), align(align) {}

        // ── Static Methods (Private) ────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto max_size() noexcept -> std::size_t {
            return std::numeric_limits<std::size_t>::max();
        }

        [[nodiscard]]
        static constexpr auto max_size_for_alignment(
            const alignment align
        ) noexcept -> std::size_t {
            return max_size() + 1 - align.value();
        }

        [[nodiscard]]
        static constexpr auto round_up(
            const std::size_t value,
            const std::size_t align
        ) noexcept -> std::size_t {
            return (value + align - 1) & ~(align - 1);
        }

    public:
        // ── Constructors (Public) ───────────────────────────────────────────
        constexpr layout() noexcept = delete;

        constexpr layout(const layout&) noexcept = default;

        constexpr layout(layout&&) noexcept = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(const layout&) noexcept -> layout& = default;

        constexpr auto operator=(layout&&) noexcept -> layout& = default;

        friend constexpr auto operator==(
            const layout&,
            const layout&
        ) noexcept -> bool = default;
        
        // ── Static Methods (Public) ─────────────────────────────────────────
        [[nodiscard]] static constexpr auto from_size_align(
            const std::size_t size,
            const alignment align
        ) noexcept -> std::expected<layout, std::error_code> {
            if (size > max_size_for_alignment(align)) [[unlikely]] {
                return std::unexpected(
                    std::make_error_code(std::errc::value_too_large)
                );
            }
            
            return layout{size, align};
        }

        [[nodiscard]]
        static constexpr auto from_size_align_unchecked(
            const std::size_t size,
            const alignment align
        ) noexcept -> layout {
            return layout{size, align};
        }

        template<typename T>
        [[nodiscard]]
        static consteval auto of() noexcept -> layout {
            return layout{
                sizeof(T),
                alignment::unchecked_construct(sizeof(T))
            };
        }
     
        template<typename T>
        [[nodiscard]]
        static constexpr auto array(
            const std::size_t size
        ) noexcept -> std::expected<layout, std::error_code> {
            constexpr std::size_t stride = sizeof(T);
            constexpr auto align = alignment::unchecked_construct(alignof(T));

            if (size > max_size_for_alignment(align) / stride) {
                return std::unexpected(
                    std::make_error_code(std::errc::value_too_large)
                );
            }

            return layout{stride * size, align};
        }
        
        // ── Methods ───────────────────────────────────────────────────────── 
        [[nodiscard]]
        constexpr auto size() const noexcept -> std::size_t {
            return this->sz;
        }

        [[nodiscard]]
        constexpr auto get_alignment() const noexcept -> alignment {
            return this->align;
        }

        [[nodiscard]]
        auto dangling() const noexcept -> std::byte* {
            return reinterpret_cast<std::byte*>(this->align.value());
        }


        [[nodiscard]] constexpr auto align_to(
            const alignment new_align
        ) const noexcept -> std::expected<layout, std::error_code> {
            return from_size_align(this->sz, std::max(this->align, new_align));
        }

        [[nodiscard]]
        constexpr auto padding_needed_for(
            const alignment align
        ) const noexcept -> std::size_t {
            return round_up(this->sz, align.value()) - this->sz;
        }

        [[nodiscard]]
        constexpr auto pad_to_align() const noexcept -> layout {
            return layout{
                round_up(this->sz, this->align.value()),
                this->align
            };
        }

        [[nodiscard]]
        constexpr auto repeat(
            const std::size_t size
        ) const noexcept -> std::expected<
            std::pair<layout, std::size_t>,
            std::error_code
        > {
            const std::size_t stride = this->pad_to_align().sz;
            if (
                stride != 0 &&
                size > max_size_for_alignment(this->align) / stride
            ) [[unlikely]] {
                return std::unexpected(
                    std::make_error_code(std::errc::value_too_large)
                );
            }
            return std::pair{layout{stride * size, this->align}, stride};
        }

        [[nodiscard]]
        constexpr auto extend(
            const layout next
        ) const noexcept -> std::expected<
            std::pair<layout, std::size_t>,
            std::error_code
        > {
            const auto new_align = alignment::unchecked_construct(
                std::max(this->align.value(), next.align.value())
            );
            const std::size_t offset = this->sz + padding_needed_for(next.align);
            const std::size_t limit = max_size_for_alignment(new_align);
            if (offset > limit || next.sz > limit - offset) [[unlikely]] {
                return std::unexpected(
                    std::make_error_code(std::errc::value_too_large)
                );
            }
            return std::pair{layout{offset + next.sz, new_align}, offset};
        }

        [[nodiscard]]
        constexpr auto repeat_packed(
            const std::size_t size
        ) const noexcept -> std::expected<layout, std::error_code> {
            if (
                this->sz != 0 &&
                size > max_size_for_alignment(this->align) / this->sz
            ) [[unlikely]] {
                return std::unexpected(
                    std::make_error_code(std::errc::value_too_large)
                );
            }

            return layout{this->sz * size, this->align};
        }

        [[nodiscard]]
        constexpr auto extend_packed(
            const layout next
        ) const noexcept -> std::expected<layout, std::error_code> {
            if (next.size() > max_size() - this->sz) [[unlikely]] {
                return std::unexpected(
                    std::make_error_code(std::errc::value_too_large)
                );
            }
            return from_size_align(this->sz + next.sz, this->align);
        }
    };
} // namespace memory

#endif // #ifndef MEMORY_LAYOUT_HPP
