#ifndef CONTAINERS_IS_TRIVIALLY_RELOCATABLE_HPP
#define CONTAINERS_IS_TRIVIALLY_RELOCATABLE_HPP

// ISO C++ Includes
#include <memory>
#include <type_traits>

// libc++'s `std::string` can be relocated, but not with AddressSanitizer,
// which is told where each string's unused bytes are.
#if defined(_LIBCPP_VERSION) && !defined(__SANITIZE_ADDRESS__)
#if defined(__has_feature)
#if !__has_feature(address_sanitizer)
#define CONTAINERS_RELOCATABLE_STRING
#endif
#else
#define CONTAINERS_RELOCATABLE_STRING
#endif
#endif

#ifdef CONTAINERS_RELOCATABLE_STRING
#include <string>
#endif

namespace containers {
    // ── `is_trivially_relocatable_v` Definition ─────────────────────────────
    // Whether a `T` can be moved to a new address by copying its bytes and
    // then forgetting the original, without calling its move constructor or
    // its destructor. Containers use this to move many elements at once.
    //
    // True for trivially copyable types. Most types that own something
    // through a pointer qualify too, but the compiler can't tell, so they have
    // to opt in, right after their definition:
    //
    //     template<>
    //     inline constexpr bool
    //         containers::is_trivially_relocatable_v<my_type> = true;
    //
    // Never opt in a type that can point into itself, or whose address is
    // stored elsewhere: its elements would be left with dangling pointers.
    // libstdc++'s `std::string` and `std::list` are two such types.
    template<typename T>
    inline constexpr bool is_trivially_relocatable_v =
        std::is_trivially_copyable_v<T>;

    // A `std::unique_ptr` is only its pointer and its deleter.
    template<typename T, typename Deleter>
    inline constexpr bool
        is_trivially_relocatable_v<std::unique_ptr<T, Deleter>> =
            is_trivially_relocatable_v<Deleter> &&
            is_trivially_relocatable_v<
                typename std::unique_ptr<T, Deleter>::pointer
            >;

#ifdef CONTAINERS_RELOCATABLE_STRING
    // Unlike libstdc++'s, libc++'s strings never point into themselves.
    template<typename CharT, typename Traits>
    inline constexpr bool is_trivially_relocatable_v<
        std::basic_string<CharT, Traits, std::allocator<CharT>>
    > = true;
#undef CONTAINERS_RELOCATABLE_STRING
#endif
} // namespace containers

#endif // CONTAINERS_IS_TRIVIALLY_RELOCATABLE_HPP
