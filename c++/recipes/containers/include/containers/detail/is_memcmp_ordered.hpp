#ifndef CONTAINERS_DETAIL_IS_MEMCMP_ORDERED_HPP
#define CONTAINERS_DETAIL_IS_MEMCMP_ORDERED_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <bit>
#include <concepts>
#include <type_traits>

namespace containers::detail {
    // ── `struct is_memcmp_ordered` Definition ───────────────────────────────
    template<typename>
    struct is_memcmp_ordered : std::false_type {};

    template<typename T>
    requires (
        std::integral<T> &&
        sizeof(T) == 1 &&
        !std::is_same_v<T, bool> &&
        std::is_unsigned_v<T>
    )
    struct is_memcmp_ordered<T> : std::true_type {};

    template<typename T>
    requires (
        std::integral<T> &&
        (sizeof(T) > 1) &&
        std::is_unsigned_v<T> &&
        (std::endian::native == std::endian::big)
    )
    struct is_memcmp_ordered<T> : std::true_type {};

    template<>
    struct is_memcmp_ordered<std::byte> : std::true_type {};

    template<typename T>
    struct is_memcmp_ordered<const T> : is_memcmp_ordered<T> {};

    template<typename T>
    struct is_memcmp_ordered<volatile T> : std::false_type{};

    template<typename T>
    struct is_memcmp_ordered<const volatile T> : std::false_type{};

    // ── Constants ───────────────────────────────────────────────────────────
    template<typename T>
    inline constexpr bool is_memcmp_ordered_v = is_memcmp_ordered<T>::value;
} // namespace containers::detail

#endif // CONTAINERS_DETAIL_IS_MEMCMP_ORDERED_HPP