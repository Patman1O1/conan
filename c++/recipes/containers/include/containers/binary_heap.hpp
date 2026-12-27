#ifndef CONTAINERS_BINARY_HEAP_HPP
#define CONTAINERS_BINARY_HEAP_HPP

// ISO C Includes

// ISO C++ Includes
#include <algorithm>
#include <concepts>
#include <format>
#include <functional>
#include <iterator>
#include <memory>
#include <ranges>
#include <type_traits>
#include <utility>

// Local Includes
#include "containers/detail/binary_heap/concepts.hpp"
#include "containers/detail/binary_heap/sift.hpp"
#include "containers/vector.hpp"

namespace containers {
    // ── `class binary_heap` Definition ──────────────────────────────────────
    // A container that gives access to its greatest element, with the same
    // interface as `std::priority_queue<T, Container, Compare>`.
    //
    // The elements are kept in a `Container`, which can be any sequence
    // container with random access iterators, `front`, `push_back` and
    // `pop_back`. Finding the greatest element takes constant time, adding an
    // element and removing the greatest one take logarithmic time, and
    // building a heap out of many elements takes linear time.
    //
    // `Compare` says which of two elements is the lesser, so with
    // `std::greater` the least element is on top instead. Equivalent elements
    // come out in no particular order.
    //
    // As with `std::priority_queue`, if comparing or moving an element throws
    // while the heap is being changed, its elements may no longer be in heap
    // order, and some may be left moved-from.
    template<
        typename T,
        typename Container = vector<T>,
        typename Compare = std::less<typename Container::value_type>
    >
    class binary_heap {
        static_assert(
            std::is_same_v<typename Container::value_type, T>,
            "containers::binary_heap: Container::value_type must be T"
        );

    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = Container::value_type;

        using reference = Container::reference;

        using const_reference = Container::const_reference;

        using size_type = Container::size_type;

        using container_type = Container;

        using value_compare = Compare;

    protected:
        // ── Fields (Protected) ──────────────────────────────────────────────
        // The standard gives these names to derived classes.
        [[no_unique_address]]
        container_type c;

        [[no_unique_address]]
        value_compare comp;

    private:
        // ── Friends ─────────────────────────────────────────────────────────
        // Formatting a heap formats its container.
        template<typename, typename>
        friend struct std::formatter;

        // ── Methods (Private) ───────────────────────────────────────────────
        // Puts all of the elements in heap order.
        constexpr void restore() {
            detail::binary_heap::heapify(
                this->c.begin(),
                std::ranges::ssize(this->c),
                this->comp
            );
        }

        // Moves the last element, which was just added, to where it belongs.
        constexpr void sift_last() {
            const auto first = this->c.begin();
            const auto last = std::ranges::ssize(this->c) - 1;
            value_type value = std::ranges::iter_move(first + last);
            detail::binary_heap::sift_up(
                first,
                0,
                last,
                std::move(value),
                this->comp
            );
        }

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr binary_heap() : c(), comp() {}

        constexpr explicit binary_heap(const value_compare& comp)
            : binary_heap(comp, container_type()) {}

        // Takes over the elements of `c`, in any order.
        constexpr binary_heap(
            const value_compare& comp,
            const container_type& c
        ) : c(c), comp(comp) {
            this->restore();
        }

        constexpr binary_heap(const value_compare& comp, container_type&& c)
            : c(std::move(c)), comp(comp) {
            this->restore();
        }

        template<std::input_iterator InputIt>
        constexpr binary_heap(
            InputIt first,
            InputIt last,
            const value_compare& comp = value_compare()
        ) : c(std::move(first), std::move(last)), comp(comp) {
            this->restore();
        }

        // The elements of `c` as well as those of `[first, last)`.
        template<std::input_iterator InputIt>
        constexpr binary_heap(
            InputIt first,
            InputIt last,
            const value_compare& comp,
            const container_type& c
        ) : c(c), comp(comp) {
            this->c.insert(this->c.end(), std::move(first), std::move(last));
            this->restore();
        }

        template<std::input_iterator InputIt>
        constexpr binary_heap(
            InputIt first,
            InputIt last,
            const value_compare& comp,
            container_type&& c
        ) : c(std::move(c)), comp(comp) {
            this->c.insert(this->c.end(), std::move(first), std::move(last));
            this->restore();
        }

        template<detail::binary_heap::container_compatible_range<T> R>
        constexpr binary_heap(
            std::from_range_t,
            R&& range,
            const value_compare& comp = value_compare()
        ) : c(std::ranges::to<container_type>(std::forward<R>(range))),
            comp(comp) {
            this->restore();
        }

        // The rest take an allocator for the container, if it uses one.
        template<typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr explicit binary_heap(const Alloc& alloc)
            : c(alloc), comp() {}

        template<typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr binary_heap(const value_compare& comp, const Alloc& alloc)
            : c(alloc), comp(comp) {}

        template<typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr binary_heap(
            const value_compare& comp,
            const container_type& c,
            const Alloc& alloc
        ) : c(c, alloc), comp(comp) {
            this->restore();
        }

        template<typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr binary_heap(
            const value_compare& comp,
            container_type&& c,
            const Alloc& alloc
        ) : c(std::move(c), alloc), comp(comp) {
            this->restore();
        }

        template<std::input_iterator InputIt, typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr binary_heap(
            InputIt first,
            InputIt last,
            const Alloc& alloc
        ) : c(std::move(first), std::move(last), alloc), comp() {
            this->restore();
        }

        template<std::input_iterator InputIt, typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr binary_heap(
            InputIt first,
            InputIt last,
            const value_compare& comp,
            const Alloc& alloc
        ) : c(std::move(first), std::move(last), alloc), comp(comp) {
            this->restore();
        }

        template<std::input_iterator InputIt, typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr binary_heap(
            InputIt first,
            InputIt last,
            const value_compare& comp,
            const container_type& c,
            const Alloc& alloc
        ) : c(c, alloc), comp(comp) {
            this->c.insert(this->c.end(), std::move(first), std::move(last));
            this->restore();
        }

        template<std::input_iterator InputIt, typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr binary_heap(
            InputIt first,
            InputIt last,
            const value_compare& comp,
            container_type&& c,
            const Alloc& alloc
        ) : c(std::move(c), alloc), comp(comp) {
            this->c.insert(this->c.end(), std::move(first), std::move(last));
            this->restore();
        }

        template<
            detail::binary_heap::container_compatible_range<T> R,
            typename Alloc
        >
        requires std::uses_allocator_v<Container, Alloc>
        constexpr binary_heap(
            std::from_range_t,
            R&& range,
            const value_compare& comp,
            const Alloc& alloc
        ) : c(std::ranges::to<container_type>(std::forward<R>(range), alloc)),
            comp(comp) {
            this->restore();
        }

        template<
            detail::binary_heap::container_compatible_range<T> R,
            typename Alloc
        >
        requires std::uses_allocator_v<Container, Alloc>
        constexpr binary_heap(
            std::from_range_t,
            R&& range,
            const Alloc& alloc
        ) : c(std::ranges::to<container_type>(std::forward<R>(range), alloc)),
            comp() {
            this->restore();
        }

        constexpr binary_heap(const binary_heap& other) = default;

        template<typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr binary_heap(const binary_heap& other, const Alloc& alloc)
            : c(other.c, alloc), comp(other.comp) {}

        // Moving leaves `other` empty. The container alone might leave it
        // with moved-from elements, which needn't be in heap order.
        constexpr binary_heap(binary_heap&& other) noexcept(
            std::is_nothrow_move_constructible_v<container_type> &&
            std::is_nothrow_move_constructible_v<value_compare>
        ) : c(std::move(other.c)), comp(std::move(other.comp)) {
            other.c.clear();
        }

        template<typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr binary_heap(binary_heap&& other, const Alloc& alloc)
            : c(std::move(other.c), alloc), comp(std::move(other.comp)) {
            other.c.clear();
        }

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~binary_heap() = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const binary_heap& other
        ) -> binary_heap& = default;

        constexpr auto operator=(binary_heap&& other) noexcept(
            std::is_nothrow_move_assignable_v<container_type> &&
            std::is_nothrow_move_assignable_v<value_compare>
        ) -> binary_heap& {
            if (this == std::addressof(other)) {
                return *this;
            }

            this->c = std::move(other.c);
            other.c.clear();
            this->comp = std::move(other.comp);
            return *this;
        }

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto empty() const -> bool { return this->c.empty(); }

        [[nodiscard]]
        constexpr auto size() const -> size_type { return this->c.size(); }

        // The greatest element. Only a non-empty heap has one.
        [[nodiscard]]
        constexpr auto top() const -> const_reference {
            return this->c.front();
        }

        constexpr void push(const value_type& value) {
            this->c.push_back(value);
            this->sift_last();
        }

        constexpr void push(value_type&& value) {
            this->c.push_back(std::move(value));
            this->sift_last();
        }

        // Adds every element of `range`, then puts the whole heap in order at
        // once, which takes linear time.
        template<detail::binary_heap::container_compatible_range<T> R>
        constexpr void push_range(R&& range) {
            if constexpr (
                requires { this->c.append_range(std::forward<R>(range)); }
            ) {
                this->c.append_range(std::forward<R>(range));
            } else {
                std::ranges::copy(range, std::back_inserter(this->c));
            }
            this->restore();
        }

        template<typename... Args>
        constexpr void emplace(Args&&... args) {
            this->c.emplace_back(std::forward<Args>(args)...);
            this->sift_last();
        }

        // Removes the greatest element. Only a non-empty heap has one.
        constexpr void pop() {
            const auto first = this->c.begin();
            const auto last = std::ranges::ssize(this->c) - 1;
            if (last > 0) {
                // The last element takes the place of the first.
                value_type value = std::ranges::iter_move(first + last);
                detail::binary_heap::sift_down(
                    first,
                    last,
                    0,
                    std::move(value),
                    this->comp
                );
            }
            this->c.pop_back();
        }

        constexpr void swap(binary_heap& other) noexcept(
            std::is_nothrow_swappable_v<container_type> &&
            std::is_nothrow_swappable_v<value_compare>
        ) {
            using std::swap;
            swap(this->c, other.c);
            swap(this->comp, other.comp);
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    template<typename Compare, typename Container>
    requires (
        !detail::binary_heap::allocator_like<Compare> &&
        !detail::binary_heap::allocator_like<Container>
    )
    binary_heap(Compare, Container)
        -> binary_heap<typename Container::value_type, Container, Compare>;

    template<
        std::input_iterator InputIt,
        typename Compare = std::less<std::iter_value_t<InputIt>>,
        typename Container = vector<std::iter_value_t<InputIt>>
    >
    requires (
        !detail::binary_heap::allocator_like<Compare> &&
        !detail::binary_heap::allocator_like<Container>
    )
    binary_heap(
        InputIt,
        InputIt,
        Compare = Compare(),
        Container = Container()
    ) -> binary_heap<std::iter_value_t<InputIt>, Container, Compare>;

    template<
        std::ranges::input_range R,
        typename Compare = std::less<std::ranges::range_value_t<R>>,
        detail::binary_heap::allocator_like Alloc =
            std::allocator<std::ranges::range_value_t<R>>
    >
    requires (!detail::binary_heap::allocator_like<Compare>)
    binary_heap(
        std::from_range_t,
        R&&,
        Compare = Compare(),
        Alloc = Alloc()
    ) -> binary_heap<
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
    binary_heap(Compare, Container, Alloc)
        -> binary_heap<typename Container::value_type, Container, Compare>;

    template<
        std::input_iterator InputIt,
        detail::binary_heap::allocator_like Alloc
    >
    binary_heap(InputIt, InputIt, Alloc)
        -> binary_heap<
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
    binary_heap(InputIt, InputIt, Compare, Alloc)
        -> binary_heap<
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
    binary_heap(InputIt, InputIt, Compare, Container, Alloc)
        -> binary_heap<typename Container::value_type, Container, Compare>;

    template<
        std::ranges::input_range R,
        detail::binary_heap::allocator_like Alloc
    >
    binary_heap(std::from_range_t, R&&, Alloc)
        -> binary_heap<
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
        binary_heap<T, Container, Compare>& lhs,
        binary_heap<T, Container, Compare>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }
} // namespace containers

// ── Allocator Support ───────────────────────────────────────────────────────
// A heap can be made with any allocator that its container can.
template<typename T, typename Container, typename Compare, typename Alloc>
struct std::uses_allocator<
    containers::binary_heap<T, Container, Compare>,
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
    containers::binary_heap<T, Container, Compare>,
    CharT
> {
private:
    // ── Type Aliases (Private) ──────────────────────────────────────────────
    using heap = containers::binary_heap<T, Container, Compare>;

    // Const, unless the container can only be formatted when it isn't.
    using maybe_const_heap = std::conditional_t<
        std::formattable<const Container, CharT>,
        const heap,
        heap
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
        maybe_const_heap& value,
        FormatContext& context
    ) const -> FormatContext::iterator {
        return this->underlying.format(value.c, context);
    }
};
#endif // #ifdef __cpp_lib_format_ranges

#endif // #ifndef CONTAINERS_BINARY_HEAP_HPP
