#ifndef CONTAINERS_CIRCULAR_ARRAY_HPP
#define CONTAINERS_CIRCULAR_ARRAY_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <iterator>

namespace containers {
    template<typename T, std::size_t N>
    class circular_array {
    public:
        using value_type = T;

        using size_type = std::size_t;

        using difference_type = std::ptrdiff_t;

        using reference = value_type&;

        using const_reference = const value_type&;

        using pointer = value_type*;

        using const_pointer = const value_type*;
    };
} // namespace containers

#endif // #ifndef CONTAINERS_CIRCULAR_ARRAY_HPP
