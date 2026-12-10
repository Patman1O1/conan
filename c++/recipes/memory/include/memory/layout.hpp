#pragma once
// A C++23 port of Rust's core::alloc::Layout.
//
// Invariants (same as Rust):
//   * align is a nonzero power of two
//   * size, rounded up to a multiple of align, does not exceed PTRDIFF_MAX
//     (Rust's isize::MAX)
// Every layout that is not built with from_size_align_unchecked satisfies
// both. The constructor is private, so nothing else can break them.

// ISO C Includes
#include <cassert>
#include <cstddef>
#include <cstdint>

// ISO C++ Includes
#include <algorithm>
#include <bit>
#include <expected>
#include <limits>
#include <new>
#include <utility>

// Local Includes
#include <memory/alignment.hpp>

namespace collections {

// Rust's LayoutError is opaque. Here it also says why it failed.
struct layout_error {
    enum class kind : std::uint8_t { invalid_alignment, size_overflow };
    kind reason;

    friend constexpr bool operator==(layout_error, layout_error) noexcept = default;
};

class layout {
public:
    using result = std::expected<layout, layout_error>;
    using result_with_offset = std::expected<std::pair<layout, std::size_t>, layout_error>;

    // Rust's isize::MAX.
    static constexpr std::size_t max_size =
        static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max());

    // ---- constructors -----------------------------------------------------

    // Layout::from_size_align
    [[nodiscard]] static constexpr result from_size_align(std::size_t size,
                                                          std::size_t align) noexcept {
        if (!std::has_single_bit(align))
            return std::unexpected(layout_error{layout_error::kind::invalid_alignment});
        if (size > max_size_for_align(align))
            return std::unexpected(layout_error{layout_error::kind::size_overflow});
        return layout{size, align};
    }

    // Layout::from_size_align_unchecked. The caller must uphold the
    // invariants. Debug builds check them, the way Rust's debug assertions do.
    [[nodiscard]] static constexpr layout from_size_align_unchecked(std::size_t size,
                                                                    std::size_t align) noexcept {
        assert(std::has_single_bit(align) && size <= max_size_for_align(align));
        return layout{size, align};
    }

    // Layout::new::<T>(). `new` is a keyword in C++, so this is named of<T>().
    template <class T>
    [[nodiscard]] static consteval layout of() noexcept {
        return layout{sizeof(T), alignof(T)};
    }

    // Layout::for_value. C++ has no DSTs, so this is the same as of<T>().
    template <class T>
    [[nodiscard]] static constexpr layout for_value(const T&) noexcept {
        return of<T>();
    }

    // Layout::array::<T>(n)
    template <class T>
    [[nodiscard]] static constexpr result array(std::size_t n) noexcept {
        // In C++ sizeof(T) >= 1 and is always a multiple of alignof(T),
        // so the stride is sizeof(T) and there is no division by zero.
        constexpr std::size_t stride = sizeof(T);
        if (n > max_size_for_align(alignof(T)) / stride)
            return std::unexpected(layout_error{layout_error::kind::size_overflow});
        return layout{stride * n, alignof(T)};
    }

    // ---- accessors --------------------------------------------------------

    [[nodiscard]] constexpr std::size_t size() const noexcept { return size_; }
    [[nodiscard]] constexpr std::size_t align() const noexcept { return align_; }

    // For passing to ::operator new(size, std::align_val_t).
    [[nodiscard]] constexpr std::align_val_t align_val() const noexcept {
        return static_cast<std::align_val_t>(align_);
    }

    // Layout::dangling(): a non-null, well-aligned pointer that must never
    // be dereferenced. Not constexpr because it needs reinterpret_cast.
    [[nodiscard]] std::byte* dangling() const noexcept {
        return reinterpret_cast<std::byte*>(align_);
    }

    // ---- transformations --------------------------------------------------

    // Layout::align_to
    [[nodiscard]] constexpr result align_to(std::size_t align) const noexcept {
        if (!std::has_single_bit(align))
            return std::unexpected(layout_error{layout_error::kind::invalid_alignment});
        return from_size_align(size_, std::max(align_, align));
    }

    // Layout::padding_needed_for (unstable in Rust). align must be a power of two.
    [[nodiscard]] constexpr std::size_t padding_needed_for(std::size_t align) const noexcept {
        assert(std::has_single_bit(align));
        return round_up(size_, align) - size_;
    }

    // Layout::pad_to_align. It cannot overflow because of the invariant.
    [[nodiscard]] constexpr layout pad_to_align() const noexcept {
        return layout{round_up(size_, align_), align_};
    }

    // Layout::repeat. Returns {layout of n elements, stride between them}.
    [[nodiscard]] constexpr result_with_offset repeat(std::size_t n) const noexcept {
        const std::size_t stride = pad_to_align().size_;
        if (stride != 0 && n > max_size_for_align(align_) / stride)
            return std::unexpected(layout_error{layout_error::kind::size_overflow});
        return std::pair{layout{stride * n, align_}, stride};
    }

    // Layout::extend. Appends `next` with C-style padding.
    // Returns {combined layout, offset of next}. The result is NOT padded
    // at the end. Call pad_to_align() on it, as Rust requires for repr(C).
    [[nodiscard]] constexpr result_with_offset extend(layout next) const noexcept {
        const std::size_t new_align = std::max(align_, next.align_);
        const std::size_t offset = size_ + padding_needed_for(next.align_);
        const std::size_t limit = max_size_for_align(new_align);
        if (offset > limit || next.size_ > limit - offset)
            return std::unexpected(layout_error{layout_error::kind::size_overflow});
        return std::pair{layout{offset + next.size_, new_align}, offset};
    }

    // Layout::repeat_packed (unstable). No padding between elements.
    [[nodiscard]] constexpr result repeat_packed(std::size_t n) const noexcept {
        if (size_ != 0 && n > max_size_for_align(align_) / size_)
            return std::unexpected(layout_error{layout_error::kind::size_overflow});
        return layout{size_ * n, align_};
    }

    // Layout::extend_packed (unstable). No padding, keeps self's alignment.
    [[nodiscard]] constexpr result extend_packed(layout next) const noexcept {
        if (next.size_ > max_size - size_)
            return std::unexpected(layout_error{layout_error::kind::size_overflow});
        return from_size_align(size_ + next.size_, align_);
    }

    friend constexpr bool operator==(const layout&, const layout&) noexcept = default;

private:
    constexpr layout(std::size_t size, std::size_t align) noexcept
        : size_{size}, align_{align} {}

    // The largest size whose round-up to `align` still fits in PTRDIFF_MAX.
    // PTRDIFF_MAX + 1 is a multiple of every valid alignment, so this is exact.
    static constexpr std::size_t max_size_for_align(std::size_t align) noexcept {
        return max_size - (align - 1);
    }

    static constexpr std::size_t round_up(std::size_t n, std::size_t align) noexcept {
        return (n + align - 1) & ~(align - 1);
    }

    std::size_t size_;
    std::size_t align_;
};

} // namespace collections
