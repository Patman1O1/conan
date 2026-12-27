#ifndef CONTAINERS_PRIORITY_QUEUE_HPP
#define CONTAINERS_PRIORITY_QUEUE_HPP

// ISO C Includes

// ISO C++ Includes
#include <format>
#include <functional>
#include <iterator>
#include <memory>
#include <ranges>
#include <type_traits>
#include <utility>

// Local Includes
#include "containers/binary_heap.hpp"
#include "containers/detail/binary_heap/concepts.hpp"
#include "containers/vector.hpp"

namespace containers {
    // ── `class priority_queue` Definition ───────────────────────────────────
    // A queue whose front is always its greatest element, with the same
    // interface as `std::priority_queue<T, Container, Compare>`.
    //
    // It is a `binary_heap` under the name that the standard uses, and all of
    // the work is done there. The base class is private, so a queue doesn't
    // convert to a heap, and the two can't be assigned to or swapped with
    // each other.
    //
    // `Container` can be any sequence container with random access iterators,
    // `front`, `push_back` and `pop_back`. Finding the greatest element takes
    // constant time, adding an element and removing the greatest one take
    // logarithmic time, and building a queue out of many elements takes linear
    // time.
    //
    // `Compare` says which of two elements is the lesser, so with
    // `std::greater` the least element is on top instead. Equivalent elements
    // come out in no particular order.
    template<
        typename T,
        typename Container = vector<T>,
        typename Compare = std::less<typename Container::value_type>
    >
    class priority_queue : private binary_heap<T, Container, Compare> {
    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using heap = binary_heap<T, Container, Compare>;

        // ── Friends ─────────────────────────────────────────────────────────
        // Formatting a queue formats its container.
        template<typename, typename>
        friend struct std::formatter;

    protected:
        // ── Fields (Protected) ──────────────────────────────────────────────
        // The standard gives these names to derived classes.
        using heap::c;

        using heap::comp;

    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using typename heap::value_type;

        using typename heap::reference;

        using typename heap::const_reference;

        using typename heap::size_type;

        using typename heap::container_type;

        using typename heap::value_compare;

        // ── Constructors ────────────────────────────────────────────────────
        // All of those that `std::priority_queue` has, except for the ones
        // below, which a class doesn't inherit.
        using heap::heap;

        constexpr priority_queue() = default;

        constexpr priority_queue(const priority_queue& other) = default;

        template<typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr priority_queue(
            const priority_queue& other,
            const Alloc& alloc
        ) : heap(static_cast<const heap&>(other), alloc) {}

        // Moving leaves `other` empty.
        constexpr priority_queue(priority_queue&& other) = default;

        template<typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr priority_queue(priority_queue&& other, const Alloc& alloc)
            : heap(static_cast<heap&&>(other), alloc) {}

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~priority_queue() = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const priority_queue& other
        ) -> priority_queue& = default;

        constexpr auto operator=(
            priority_queue&& other
        ) -> priority_queue& = default;

        // ── Methods ─────────────────────────────────────────────────────────
        using heap::empty;

        using heap::size;

        using heap::top;

        using heap::push;

        using heap::push_range;

        using heap::emplace;

        using heap::pop;

        constexpr void swap(priority_queue& other) noexcept(
            std::is_nothrow_swappable_v<container_type> &&
            std::is_nothrow_swappable_v<value_compare>
        ) {
            heap::swap(other);
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    template<typename Compare, typename Container>
    requires (
        !detail::binary_heap::allocator_like<Compare> &&
        !detail::binary_heap::allocator_like<Container>
    )
    priority_queue(Compare, Container)
        -> priority_queue<typename Container::value_type, Container, Compare>;

    template<
        std::input_iterator InputIt,
        typename Compare = std::less<std::iter_value_t<InputIt>>,
        typename Container = vector<std::iter_value_t<InputIt>>
    >
    requires (
        !detail::binary_heap::allocator_like<Compare> &&
        !detail::binary_heap::allocator_like<Container>
    )
    priority_queue(
        InputIt,
        InputIt,
        Compare = Compare(),
        Container = Container()
    ) -> priority_queue<std::iter_value_t<InputIt>, Container, Compare>;

    template<
        std::ranges::input_range R,
        typename Compare = std::less<std::ranges::range_value_t<R>>,
        detail::binary_heap::allocator_like Alloc =
            std::allocator<std::ranges::range_value_t<R>>
    >
    requires (!detail::binary_heap::allocator_like<Compare>)
    priority_queue(
        std::from_range_t,
        R&&,
        Compare = Compare(),
        Alloc = Alloc()
    ) -> priority_queue<
            std::ranges::range_value_t<R>,
            vector<std::ranges::range_value_t<R>, Alloc>,
            Compare
        >;

    template<
        typename Compare,
        typename Container,
        detail::binary_heap::allocator_like Alloc
    >
    requires (
        !detail::binary_heap::allocator_like<Compare> &&
        !detail::binary_heap::allocator_like<Container> &&
        std::uses_allocator_v<Container, Alloc>
    )
    priority_queue(Compare, Container, Alloc)
        -> priority_queue<typename Container::value_type, Container, Compare>;

    template<
        std::input_iterator InputIt,
        detail::binary_heap::allocator_like Alloc
    >
    priority_queue(InputIt, InputIt, Alloc)
        -> priority_queue<
            std::iter_value_t<InputIt>,
            vector<std::iter_value_t<InputIt>, Alloc>,
            std::less<std::iter_value_t<InputIt>>
        >;

    template<
        std::input_iterator InputIt,
        typename Compare,
        detail::binary_heap::allocator_like Alloc
    >
    requires (!detail::binary_heap::allocator_like<Compare>)
    priority_queue(InputIt, InputIt, Compare, Alloc)
        -> priority_queue<
            std::iter_value_t<InputIt>,
            vector<std::iter_value_t<InputIt>, Alloc>,
            Compare
        >;

    template<
        std::input_iterator InputIt,
        typename Compare,
        typename Container,
        detail::binary_heap::allocator_like Alloc
    >
    requires (
        !detail::binary_heap::allocator_like<Compare> &&
        !detail::binary_heap::allocator_like<Container> &&
        std::uses_allocator_v<Container, Alloc>
    )
    priority_queue(InputIt, InputIt, Compare, Container, Alloc)
        -> priority_queue<typename Container::value_type, Container, Compare>;

    template<
        std::ranges::input_range R,
        detail::binary_heap::allocator_like Alloc
    >
    priority_queue(std::from_range_t, R&&, Alloc)
        -> priority_queue<
            std::ranges::range_value_t<R>,
            vector<std::ranges::range_value_t<R>, Alloc>,
            std::less<std::ranges::range_value_t<R>>
        >;

    // ── Functions ───────────────────────────────────────────────────────────
    template<typename T, typename Container, typename Compare>
    requires (
        std::is_swappable_v<Container> &&
        std::is_swappable_v<Compare>
    )
    constexpr void swap(
        priority_queue<T, Container, Compare>& lhs,
        priority_queue<T, Container, Compare>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }
} // namespace containers

// ── Allocator Support ───────────────────────────────────────────────────────
// A queue can be made with any allocator that its container can.
template<typename T, typename Container, typename Compare, typename Alloc>
struct std::uses_allocator<
    containers::priority_queue<T, Container, Compare>,
    Alloc
> : std::uses_allocator<Container, Alloc>::type {};

// ── Formatting ──────────────────────────────────────────────────────────────
#ifdef __cpp_lib_format_ranges
// Formats the elements as a range, in the order the container holds them.
template<
    typename T,
    typename Container,
    typename Compare,
    typename CharT
>
requires std::formattable<Container, CharT>
struct std::formatter<
    containers::priority_queue<T, Container, Compare>,
    CharT
> {
private:
    // ── Type Aliases (Private) ──────────────────────────────────────────────
    using queue = containers::priority_queue<T, Container, Compare>;

    // Const, unless the container can only be formatted when it isn't.
    using maybe_const_queue = std::conditional_t<
        std::formattable<const Container, CharT>,
        const queue,
        queue
    >;

    // ── Fields ──────────────────────────────────────────────────────────────
    std::range_formatter<T, CharT> underlying;

public:
    // ── Methods ─────────────────────────────────────────────────────────────
    template<typename ParseContext>
    constexpr auto parse(ParseContext& context) -> ParseContext::iterator {
        return this->underlying.parse(context);
    }

    template<typename FormatContext>
    auto format(
        maybe_const_queue& value,
        FormatContext& context
    ) const -> FormatContext::iterator {
        return this->underlying.format(value.c, context);
    }
};
#endif // #ifdef __cpp_lib_format_ranges

#endif // #ifndef CONTAINERS_PRIORITY_QUEUE_HPP
