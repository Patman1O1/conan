#ifndef CONTAINERS_STACK_HPP
#define CONTAINERS_STACK_HPP

// ISO C Includes

// ISO C++ Includes
#include <algorithm>
#include <compare>
#include <format>
#include <iterator>
#include <memory>
#include <ranges>
#include <type_traits>
#include <utility>

// Local Includes
#include "containers/deque.hpp"
#include "containers/detail/stack/concepts.hpp"

namespace containers {
    // ── `class stack` Definition ────────────────────────────────────────────
    // A container that gives access to its newest element, interchangeable
    // with C++26's `std::stack<T, Container>`.
    //
    // The elements are kept in a `Container`, which can be any sequence
    // container with `back`, `push_back` and `pop_back`. The top of the stack
    // is the back of the container, and each operation does just what the
    // container's own does, with the same cost and the same guarantees if an
    // exception is thrown.
    template<typename T, typename Container = deque<T>>
    class stack {
        static_assert(
            std::is_same_v<typename Container::value_type, T>,
            "containers::stack: Container::value_type must be T"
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
        // Comparing stacks compares their containers.
        template<typename U, typename C>
        friend constexpr auto operator==(
            const stack<U, C>& lhs,
            const stack<U, C>& rhs
        ) -> bool;

        template<typename U, typename C>
        friend constexpr auto operator!=(
            const stack<U, C>& lhs,
            const stack<U, C>& rhs
        ) -> bool;

        template<typename U, typename C>
        friend constexpr auto operator<(
            const stack<U, C>& lhs,
            const stack<U, C>& rhs
        ) -> bool;

        template<typename U, typename C>
        friend constexpr auto operator>(
            const stack<U, C>& lhs,
            const stack<U, C>& rhs
        ) -> bool;

        template<typename U, typename C>
        friend constexpr auto operator<=(
            const stack<U, C>& lhs,
            const stack<U, C>& rhs
        ) -> bool;

        template<typename U, typename C>
        friend constexpr auto operator>=(
            const stack<U, C>& lhs,
            const stack<U, C>& rhs
        ) -> bool;

        template<typename U, std::three_way_comparable C>
        friend constexpr auto operator<=>(
            const stack<U, C>& lhs,
            const stack<U, C>& rhs
        ) -> std::compare_three_way_result_t<C>;

        // Formatting a stack formats its container.
        template<typename, typename>
        friend struct std::formatter;

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr stack() : c() {}

        // Takes over the elements of `c`, whose last element is the top.
        constexpr explicit stack(const container_type& c) : c(c) {}

        constexpr explicit stack(container_type&& c) : c(std::move(c)) {}

        // Pushes the elements in order, so the last one is the top.
        template<std::input_iterator InputIt>
        constexpr stack(InputIt first, InputIt last)
            : c(std::move(first), std::move(last)) {}

        template<detail::stack::container_compatible_range<T> R>
        constexpr stack(std::from_range_t, R&& range)
            : c(std::ranges::to<container_type>(std::forward<R>(range))) {}

        // The rest take an allocator for the container, if it uses one.
        template<typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr explicit stack(const Alloc& alloc) : c(alloc) {}

        template<typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr stack(const container_type& c, const Alloc& alloc)
            : c(c, alloc) {}

        template<typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr stack(container_type&& c, const Alloc& alloc)
            : c(std::move(c), alloc) {}

        template<std::input_iterator InputIt, typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr stack(InputIt first, InputIt last, const Alloc& alloc)
            : c(std::move(first), std::move(last), alloc) {}

        template<
            detail::stack::container_compatible_range<T> R,
            typename Alloc
        >
        requires std::uses_allocator_v<Container, Alloc>
        constexpr stack(std::from_range_t, R&& range, const Alloc& alloc)
            : c(
                std::ranges::to<container_type>(std::forward<R>(range), alloc)
            ) {}

        constexpr stack(const stack& other) = default;

        template<typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr stack(const stack& other, const Alloc& alloc)
            : c(other.c, alloc) {}

        constexpr stack(stack&& other) = default;

        template<typename Alloc>
        requires std::uses_allocator_v<Container, Alloc>
        constexpr stack(stack&& other, const Alloc& alloc)
            : c(std::move(other.c), alloc) {}

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~stack() = default;

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(const stack& other) -> stack& = default;

        constexpr auto operator=(stack&& other) -> stack& = default;

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto empty() const -> bool { return this->c.empty(); }

        [[nodiscard]]
        constexpr auto size() const -> size_type { return this->c.size(); }

        // The newest element. Only a non-empty stack has one.
        [[nodiscard]]
        constexpr auto top() -> reference { return this->c.back(); }

        [[nodiscard]]
        constexpr auto top() const -> const_reference {
            return this->c.back();
        }

        constexpr void push(const value_type& value) {
            this->c.push_back(value);
        }

        constexpr void push(value_type&& value) {
            this->c.push_back(std::move(value));
        }

        // Pushes every element of `range` in order, so its last one ends up
        // on top.
        template<detail::stack::container_compatible_range<T> R>
        constexpr void push_range(R&& range) {
            if constexpr (
                requires { this->c.append_range(std::forward<R>(range)); }
            ) {
                this->c.append_range(std::forward<R>(range));
            } else {
                std::ranges::copy(range, std::back_inserter(this->c));
            }
        }

        // Returns whatever the container's `emplace_back` does, which is
        // normally a reference to the new element.
        template<typename... Args>
        constexpr auto emplace(Args&&... args) -> decltype(auto) {
            return this->c.emplace_back(std::forward<Args>(args)...);
        }

        // Removes the newest element. Only a non-empty stack has one.
        constexpr void pop() { this->c.pop_back(); }

        constexpr void swap(stack& other) noexcept(
            std::is_nothrow_swappable_v<container_type>
        ) {
            using std::swap;
            swap(this->c, other.c);
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    template<typename Container>
    requires (!detail::stack::allocator_like<Container>)
    stack(Container) -> stack<typename Container::value_type, Container>;

    template<std::input_iterator InputIt>
    stack(InputIt, InputIt) -> stack<std::iter_value_t<InputIt>>;

    template<std::ranges::input_range R>
    stack(std::from_range_t, R&&) -> stack<std::ranges::range_value_t<R>>;

    template<typename Container, detail::stack::allocator_like Alloc>
    requires (
        !detail::stack::allocator_like<Container> &&
        std::uses_allocator_v<Container, Alloc>
    )
    stack(Container, Alloc)
        -> stack<typename Container::value_type, Container>;

    template<
        std::input_iterator InputIt,
        detail::stack::allocator_like Alloc
    >
    stack(InputIt, InputIt, Alloc)
        -> stack<
            std::iter_value_t<InputIt>,
            deque<std::iter_value_t<InputIt>, Alloc>
        >;

    template<
        std::ranges::input_range R,
        detail::stack::allocator_like Alloc
    >
    stack(std::from_range_t, R&&, Alloc)
        -> stack<
            std::ranges::range_value_t<R>,
            deque<std::ranges::range_value_t<R>, Alloc>
        >;

    // ── Operators ───────────────────────────────────────────────────────────
    // Each one applies the same operator to the containers, which compare
    // from the bottom of the stack to the top.
    template<typename T, typename Container>
    [[nodiscard]]
    constexpr auto operator==(
        const stack<T, Container>& lhs,
        const stack<T, Container>& rhs
    ) -> bool {
        return lhs.c == rhs.c;
    }

    template<typename T, typename Container>
    [[nodiscard]]
    constexpr auto operator!=(
        const stack<T, Container>& lhs,
        const stack<T, Container>& rhs
    ) -> bool {
        return lhs.c != rhs.c;
    }

    template<typename T, typename Container>
    [[nodiscard]]
    constexpr auto operator<(
        const stack<T, Container>& lhs,
        const stack<T, Container>& rhs
    ) -> bool {
        return lhs.c < rhs.c;
    }

    template<typename T, typename Container>
    [[nodiscard]]
    constexpr auto operator>(
        const stack<T, Container>& lhs,
        const stack<T, Container>& rhs
    ) -> bool {
        return lhs.c > rhs.c;
    }

    template<typename T, typename Container>
    [[nodiscard]]
    constexpr auto operator<=(
        const stack<T, Container>& lhs,
        const stack<T, Container>& rhs
    ) -> bool {
        return lhs.c <= rhs.c;
    }

    template<typename T, typename Container>
    [[nodiscard]]
    constexpr auto operator>=(
        const stack<T, Container>& lhs,
        const stack<T, Container>& rhs
    ) -> bool {
        return lhs.c >= rhs.c;
    }

    template<typename T, std::three_way_comparable Container>
    [[nodiscard]]
    constexpr auto operator<=>(
        const stack<T, Container>& lhs,
        const stack<T, Container>& rhs
    ) -> std::compare_three_way_result_t<Container> {
        return lhs.c <=> rhs.c;
    }

    // ── Functions ───────────────────────────────────────────────────────────
    template<typename T, typename Container>
    requires std::is_swappable_v<Container>
    constexpr void swap(
        stack<T, Container>& lhs,
        stack<T, Container>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }
} // namespace containers

// ── Allocator Support ───────────────────────────────────────────────────────
// A stack can be made with any allocator that its container can.
template<typename T, typename Container, typename Alloc>
struct std::uses_allocator<containers::stack<T, Container>, Alloc>
    : std::uses_allocator<Container, Alloc>::type {};

// ── Formatting ──────────────────────────────────────────────────────────────
#ifdef __cpp_lib_format_ranges
// Formats the elements as a range, from the bottom of the stack to the top.
template<typename T, typename Container, typename CharT>
requires std::formattable<Container, CharT>
struct std::formatter<containers::stack<T, Container>, CharT> {
private:
    // ── Type Aliases (Private) ──────────────────────────────────────────────
    using stack = containers::stack<T, Container>;

    // Const, unless the container can only be formatted when it isn't.
    using maybe_const_stack = std::conditional_t<
        std::formattable<const Container, CharT>,
        const stack,
        stack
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
        maybe_const_stack& value,
        FormatContext& context
    ) const -> FormatContext::iterator {
        return this->underlying.format(value.c, context);
    }
};
#endif // #ifdef __cpp_lib_format_ranges

#endif // #ifndef CONTAINERS_STACK_HPP
