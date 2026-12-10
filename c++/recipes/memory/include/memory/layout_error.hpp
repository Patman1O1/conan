#ifndef MEMORY_LAYOUT_ERROR_HPP
#define MEMORY_LAYOUT_ERROR_HPP

// ISO C Includes
#include <cstdint>

namespace memory {
    // ── `layout_error` Definition ───────────────────────────────────────────
    enum class layout_error : std::uint8_t {
        size_overflow
    };
} // namespace memory

#endif // #ifndef MEMORY_LAYOUT_ERROR_HPP
