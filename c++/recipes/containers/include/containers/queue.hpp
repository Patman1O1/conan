#ifndef CONTAINERS_QUEUE_HPP
#define CONTAINERS_QUEUE_HPP

// ISO C Includes

// ISO C++ Includes
#include <algorithm>
#include <compare>
#include <concepts>
#include <format>
#include <iterator>
#include <memory>
#include <ranges>
#include <type_traits>
#include <utility>

// Local Includes
#include "containers/deque.hpp"
#include "containers/detail/queue/concepts.hpp"

namespace containers {
    // ── `class queue` Definition ────────────────────────────────────────────
    // A first-in, first-out queue, interchangeable with C++26's
    // `std::queue<T, Container>`.
    //
    // The elements are kept in a `Container`, which can be any sequence
    // container with `front`, `back`, `push_back` and `pop_front`. Elements
    // are added at its back and removed from its front, so each operation
    // costs what it costs the container, and gives the same guarantees when
    // an element throws.
    template<typename T, typename Container = deque<T>>
    class queue {
        static_assert(
            std::is_same_v<typename Container::value_type, T>,
            "containers::queue: Container::value_type must be T"
        );

    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = Container::value_type;

        using reference = Container::reference;

        using const_reference = Container::const_reference;

        using size_type = Container::size_type;

        using container_type = Container;

    protected:
        // ── Fields (Protected) ──────────────────────────────────────────────
        // The standard gives this name to derived classes.
        container_type c;

    private:
        // ── Friends ─────────────────────────────────────────────────────────
        // Formatting a queue formats its container.
        template<typename, typename>
        friend struct std::formatter;

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr queue() : c() {}

        // Takes over the elements of `c`, whose first is the front.
        constexpr explicit queue(const container_type& c) : c(c) {}

        constexpr explicit queue(container_type&& c) : c(std::move(c)) {}

        template<std::input_iterator InputIt>
        constexpr queue(InputIt first, InputIt last)
            : c(std::move(first), std::move(last)) {}

        template<detail::queue::container_compatible_range<T> R>
        constexpr queue(std::from_range_t, R&& range)
            : c(std::ranges::to<container_type>(std::forward<R>(range))) {}

        // The rest take an allocator for the container, if it uses one.
        template<typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr explicit queue(const Alloc& alloc) : c(alloc) {}

        template<typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr queue(const container_type& c, const Alloc& alloc)
            : c(c, alloc) {}

        template<typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr queue(container_type&& c, const Alloc& alloc)
            : c(std::move(c), alloc) {}

        template<std::input_iterator InputIt, typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr queue(InputIt first, InputIt last, const Alloc& alloc)
            : c(std::move(first), std::move(last), alloc) {}

        template<
            detail::queue::container_compatible_range<T> R,
            typename Alloc
        >
        requires std::uses_allocator_v<Container, Alloc>
        constexpr queue(std::from_range_t, R&& range, const Alloc& alloc)
            : c(
                std::ranges::to<container_type>(std::forward<R>(range), alloc)
            ) {}

        constexpr queue(const queue& other) = default;

        template<typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr queue(const queue& other, const Alloc& alloc)
            : c(other.c, alloc) {}

        // Leaves `other` with whatever the container leaves behind when it's
        // moved from.
        constexpr queue(queue&& other) = default;

        template<typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr queue(queue&& other, const Alloc& alloc)
            : c(std::move(other.c), alloc) {}

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~queue() = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(const queue& other) -> queue& = default;

        constexpr auto operator=(queue&& other) -> queue& = default;

        // Queues compare as their containers do. Each operator uses the
        // container's own, in case it doesn't have them all.
        [[nodiscard]]
        friend constexpr auto operator==(
            const queue& lhs,
            const queue& rhs
        ) -> bool
        requires requires { { lhs.c == rhs.c } -> std::convertible_to<bool>; }
        {
            return lhs.c == rhs.c;
        }

        [[nodiscard]]
        friend constexpr auto operator!=(
            const queue& lhs,
            const queue& rhs
        ) -> bool
        requires requires { { lhs.c != rhs.c } -> std::convertible_to<bool>; }
        {
            return lhs.c != rhs.c;
        }

        [[nodiscard]]
        friend constexpr auto operator<(
            const queue& lhs,
            const queue& rhs
        ) -> bool
        requires requires { { lhs.c < rhs.c } -> std::convertible_to<bool>; }
        {
            return lhs.c < rhs.c;
        }

        [[nodiscard]]
        friend constexpr auto operator>(
            const queue& lhs,
            const queue& rhs
        ) -> bool
        requires requires { { lhs.c > rhs.c } -> std::convertible_to<bool>; }
        {
            return lhs.c > rhs.c;
        }

        [[nodiscard]]
        friend constexpr auto operator<=(
            const queue& lhs,
            const queue& rhs
        ) -> bool
        requires requires { { lhs.c <= rhs.c } -> std::convertible_to<bool>; }
        {
            return lhs.c <= rhs.c;
        }

        [[nodiscard]]
        friend constexpr auto operator>=(
            const queue& lhs,
            const queue& rhs
        ) -> bool
        requires requires { { lhs.c >= rhs.c } -> std::convertible_to<bool>; }
        {
            return lhs.c >= rhs.c;
        }

        [[nodiscard]]
        friend constexpr auto operator<=>(
            const queue& lhs,
            const queue& rhs
        )
        requires std::three_way_comparable<Container>
        {
            return lhs.c <=> rhs.c;
        }

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto empty() const -> bool { return this->c.empty(); }

        [[nodiscard]]
        constexpr auto size() const -> size_type { return this->c.size(); }

        // The oldest element, which is the next to be removed. Only a
        // non-empty queue has one.
        [[nodiscard]]
        constexpr auto front() -> reference { return this->c.front(); }

        [[nodiscard]]
        constexpr auto front() const -> const_reference {
            return this->c.front();
        }

        // The newest element. Only a non-empty queue has one.
        [[nodiscard]]
        constexpr auto back() -> reference { return this->c.back(); }

        [[nodiscard]]
        constexpr auto back() const -> const_reference {
            return this->c.back();
        }

        constexpr void push(const value_type& value) {
            this->c.push_back(value);
        }

        constexpr void push(value_type&& value) {
            this->c.push_back(std::move(value));
        }

        // Adds every element of `range`, in order.
        template<detail::queue::container_compatible_range<T> R>
        constexpr void push_range(R&& range) {
            if constexpr (
                requires { this->c.append_range(std::forward<R>(range)); }
            ) {
                this->c.append_range(std::forward<R>(range));
            } else {
                std::ranges::copy(range, std::back_inserter(this->c));
            }
        }

        // Returns what the container's `emplace_back` does, which is usually
        // a reference to the new element.
        template<typename... Args>
        constexpr auto emplace(Args&&... args) -> decltype(auto) {
            return this->c.emplace_back(std::forward<Args>(args)...);
        }

        // Removes the oldest element. Only a non-empty queue has one.
        constexpr void pop() { this->c.pop_front(); }

        constexpr void swap(queue& other) noexcept(
            std::is_nothrow_swappable_v<container_type>
        ) {
            using std::swap;
            swap(this->c, other.c);
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    template<typename Container>
    requires (!detail::queue::allocator_like<Container>)
    queue(Container) -> queue<typename Container::value_type, Container>;

    template<std::input_iterator InputIt>
    queue(InputIt, InputIt) -> queue<std::iter_value_t<InputIt>>;

    template<std::ranges::input_range R>
    queue(std::from_range_t, R&&) -> queue<std::ranges::range_value_t<R>>;

    template<typename Container, detail::queue::allocator_like Alloc>
    requires (
        !detail::queue::allocator_like<Container> &&
        std::uses_allocator_v<Container, Alloc>
    )
    queue(Container, Alloc)
        -> queue<typename Container::value_type, Container>;

    template<
        std::input_iterator InputIt,
        detail::queue::allocator_like Alloc
    >
    queue(InputIt, InputIt, Alloc)
        -> queue<
            std::iter_value_t<InputIt>,
            deque<std::iter_value_t<InputIt>, Alloc>
        >;

    template<
        std::ranges::input_range R,
        detail::queue::allocator_like Alloc
    >
    queue(std::from_range_t, R&&, Alloc)
        -> queue<
            std::ranges::range_value_t<R>,
            deque<std::ranges::range_value_t<R>, Alloc>
        >;

    // ── Functions ───────────────────────────────────────────────────────────
    template<typename T, typename Container>
    requires std::is_swappable_v<Container>
    constexpr void swap(
        queue<T, Container>& lhs,
        queue<T, Container>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }
} // namespace containers

// ── Allocator Support ───────────────────────────────────────────────────────
// A queue can be made with any allocator that its container can.
template<typename T, typename Container, typename Alloc>
struct std::uses_allocator<containers::queue<T, Container>, Alloc>
    : std::uses_allocator<Container, Alloc>::type {};

// ── Formatting ──────────────────────────────────────────────────────────────
#ifdef __cpp_lib_format_ranges
// Formats the elements as a range, from the front to the back.
template<typename T, typename Container, typename CharT>
requires std::formattable<Container, CharT>
struct std::formatter<containers::queue<T, Container>, CharT> {
private:
    // ── Type Aliases (Private) ──────────────────────────────────────────────
    using queue = containers::queue<T, Container>;

    // Const, unless the container can only be formatted when it isn't.
    static constexpr bool is_const =
        std::formattable<const Container, CharT>;

    using maybe_const_queue =
        std::conditional_t<is_const, const queue, queue>;

    using container_view = std::ranges::ref_view<
        std::conditional_t<is_const, const Container, Container>
    >;

    // ── Fields ──────────────────────────────────────────────────────────────
    std::formatter<container_view, CharT> underlying;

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
        return this->underlying.format(container_view(value.c), context);
    }
};
#endif // #ifdef __cpp_lib_format_ranges

#endif // #ifndef CONTAINERS_QUEUE_HPP
