#ifndef CONTAINERS_DETAIL_BINARY_HEAP_SIFT_HPP
#define CONTAINERS_DETAIL_BINARY_HEAP_SIFT_HPP

// ISO C Includes

// ISO C++ Includes
#include <iterator>
#include <utility>

// Local Includes

namespace containers::detail::binary_heap {
    // The elements of a heap are the nodes of a binary tree, stored level by
    // level: the children of the element at `i` are at `2 * i + 1` and
    // `2 * i + 2`. No element is ordered before one of its children, so the
    // first element is a greatest one.
    //
    // These functions move elements around a gap: a place whose element has
    // been moved out, and which can be assigned to.

    // ── Functions ───────────────────────────────────────────────────────────
    // Moves the gap up from `gap` until `value` belongs in it, but no higher
    // than `top`, and puts `value` there.
    template<std::random_access_iterator It, typename Compare>
    constexpr void sift_up(
        const It first,
        const std::iter_difference_t<It> top,
        std::iter_difference_t<It> gap,
        std::iter_value_t<It> value,
        Compare& comp
    ) {
        while (gap > top) {
            const std::iter_difference_t<It> parent = (gap - 1) / 2;
            if (!static_cast<bool>(comp(first[parent], value))) {
                break;
            }
            first[gap] = std::ranges::iter_move(first + parent);
            gap = parent;
        }
        first[gap] = std::move(value);
    }

    // Moves the gap at `top` down until `value` belongs in it, and puts
    // `value` there. The elements below `top` must already be in heap order.
    //
    // `value` usually comes from the bottom of the heap and belongs near it.
    // So the gap first goes all the way down, which takes one comparison for
    // each level rather than two, and then back up to where `value` belongs.
    template<std::random_access_iterator It, typename Compare>
    constexpr void sift_down(
        const It first,
        const std::iter_difference_t<It> size,
        const std::iter_difference_t<It> top,
        std::iter_value_t<It> value,
        Compare& comp
    ) {
        std::iter_difference_t<It> gap = top;

        // While the gap has two children, the greater one fills it.
        while (gap < (size - 1) / 2) {
            std::iter_difference_t<It> child = 2 * gap + 2;
            if (static_cast<bool>(comp(first[child], first[child - 1]))) {
                --child;
            }
            first[gap] = std::ranges::iter_move(first + child);
            gap = child;
        }

        // In a heap of even size, the last element has no sibling.
        if (size % 2 == 0 && gap == size / 2 - 1) {
            const std::iter_difference_t<It> child = size - 1;
            first[gap] = std::ranges::iter_move(first + child);
            gap = child;
        }

        sift_up(first, top, gap, std::move(value), comp);
    }

    // Puts `size` elements in heap order, in linear time.
    template<std::random_access_iterator It, typename Compare>
    constexpr void heapify(
        const It first,
        const std::iter_difference_t<It> size,
        Compare& comp
    ) {
        // From the last element that has a child back to the first.
        for (std::iter_difference_t<It> top = size / 2; top > 0;) {
            --top;
            std::iter_value_t<It> value = std::ranges::iter_move(first + top);
            sift_down(first, size, top, std::move(value), comp);
        }
    }
} // namespace containers::detail::binary_heap

#endif // #ifndef CONTAINERS_DETAIL_BINARY_HEAP_SIFT_HPP
