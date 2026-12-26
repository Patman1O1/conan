#ifndef CONTAINERS_VECTOR_HPP
#define CONTAINERS_VECTOR_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <iterator>
#include <memory>

namespace containers {
    template<typename T, typename Allocator = std::allocator<T>>
    class vector {
    public:
        using value_type = T;

        using allocator_type = Allocator;

        using size_type = std::size_t;

        using difference_type = std::ptrdiff_t;

        using reference = value_type&;

        using const_reference = const value_type&;

        using pointer = value_type*;

        using const_pointer = const value_type*;

        using iterator = pointer;

        using const_iterator = const_pointer;

        using reverse_iterator = std::reverse_iterator<iterator>;

        using const_reverse_iterator = std::reverse_iterator<const_iterator>;
    };
} // namespace containers

#endif // #ifndef CONTAINERS_VECTOR_HPP
