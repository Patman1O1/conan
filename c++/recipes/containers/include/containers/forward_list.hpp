#ifndef CONTAINERS_FORWARD_LIST_HPP
#define CONTAINERS_FORWARD_LIST_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <memory>

// Local Includes

namespace containers {
    // ── `class forward_list` Definition ─────────────────────────────────────
    template<typename T, typename Allocator = std::allocator<T>>
    class forward_list {
    public:
        using value_type = T;

        using size_type = std::size_t;
    };
} // namespace containers

#endif // #ifndef CONTAINERS_FORWARD_LIST_HPP
