#ifndef CONTAINERS_INTRUSIVE_CIRCULAR_LIST_HPP
#define CONTAINERS_INTRUSIVE_CIRCULAR_LIST_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <compare>
#include <concepts>
#include <functional>
#include <iterator>
#include <limits>
#include <memory>
#include <ranges>
#include <type_traits>
#include <utility>

// Local Includes
#include "containers/detail/intrusive_circular_list/concepts.hpp"
#include "containers/detail/intrusive_circular_list/const_iterator.hpp"
#include "containers/detail/intrusive_circular_list/hook.hpp"
#include "containers/detail/intrusive_circular_list/hook_traits.hpp"
#include "containers/detail/intrusive_circular_list/iterator.hpp"
#include "containers/detail/intrusive_circular_list/node_base.hpp"
#include "containers/detail/intrusive_circular_list/sentinel.hpp"
#include "containers/detail/synth_three_way_fn.hpp"

namespace containers {
    // ── `class intrusive_circular_list` Definition ──────────────────────────
    // A circular doubly linked list of objects that live elsewhere. `T` must
    // publicly inherit from `intrusive_circular_list_hook<Tag>`, which holds
    // the links:
    //
    //     struct task : intrusive_circular_list_hook<> { int id; };
    //
    // The list never allocates, copies or destroys elements. Whoever owns an
    // object must keep it alive, and in the same place, while it is in a
    // list. An object can be in only one list for each tag at a time, so
    // whatever is inserted must not be linked yet. Elements that leave a
    // list, also when the list is destroyed, are unlinked and can be inserted
    // again.
    //
    // Otherwise this works like `circular_list`: incrementing `end()` gives
    // `begin()`, and decrementing `begin()` gives `end()`.
    //
    // The functions that take a disposer call it with a pointer to each
    // element removed, once it is unlinked, so `std::default_delete<T>` can
    // free elements made with `new`. A disposer must not throw.
    template<typename T, typename Tag = void>
    class intrusive_circular_list {
        static_assert(
            std::is_same_v<T, std::remove_cv_t<T>>,
            "containers::intrusive_circular_list: T must not be const or "
            "volatile"
        );

    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        using tag_type = Tag;

        using hook_type = intrusive_circular_list_hook<Tag>;

        using size_type = std::size_t;

        using difference_type = std::ptrdiff_t;

        using reference = value_type&;

        using const_reference = const value_type&;

        using pointer = value_type*;

        using const_pointer = const value_type*;

        using iterator = detail::intrusive_circular_list::iterator<T, Tag>;

        using const_iterator =
            detail::intrusive_circular_list::const_iterator<T, Tag>;

        using reverse_iterator = std::reverse_iterator<iterator>;

        using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using node_base = detail::intrusive_circular_list::node_base;

        using sentinel = detail::intrusive_circular_list::sentinel;

        using hook_traits =
            detail::intrusive_circular_list::hook_traits<T, Tag>;

        // ── Fields ──────────────────────────────────────────────────────────
        // Comes after the last element, and before the first one.
        sentinel ring;

        size_type count;

        // ── Static Methods (Private) ────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto value_of(
            node_base* const node
        ) noexcept -> reference {
            return hook_traits::to_value(node);
        }

        // The disposer for elements that are only unlinked.
        static constexpr void keep(const pointer) noexcept {}

        // ── Methods (Private) ───────────────────────────────────────────────
        // Makes `left` and `right` neighbours. Either may be `ring`: the
        // first element comes after it, and the last one before it.
        constexpr void join(
            node_base* const left,
            node_base* const right
        ) noexcept {
            right->links_.prev = left;
            if (left == &this->ring) {
                this->ring.head = right;
            } else {
                left->links_.next = right;
            }
        }

        // Moves the `n` nodes from `first` to `last`, both included, out of
        // `other` and to just before `where`, which must not be one of them.
        constexpr void relink(
            node_base* const where,
            intrusive_circular_list& other,
            node_base* const first,
            node_base* const last,
            const size_type n
        ) noexcept {
            other.join(first->links_.prev, last->links_.next);
            other.count -= n;

            this->join(where->links_.prev, first);
            this->join(last, where);
            this->count += n;
        }

        // Links the first and last nodes to this list's own sentinel, after
        // `ring` was given the nodes of another list.
        constexpr void close_ring() noexcept {
            if (this->empty()) {
                this->join(&this->ring, &this->ring);
            } else {
                this->join(&this->ring, this->ring.head);
                this->join(this->ring.links_.prev, &this->ring);
            }
        }

        // Exchanges all nodes with `other`. The two sentinels stay where they
        // are, so each ring is closed again around its new one.
        constexpr void swap_nodes(intrusive_circular_list& other) noexcept {
            using std::swap;
            swap(this->ring.head, other.ring.head);
            swap(this->ring.links_.prev, other.ring.links_.prev);
            swap(this->count, other.count);
            this->close_ring();
            other.close_ring();
        }

        // Merges two neighbouring sorted runs: the one from `left` up to
        // `right`, and the one of at most `n` nodes from `right`. Returns the
        // node after them. Every node stays linked throughout, so none is
        // lost if `comp` throws.
        template<typename Compare>
        constexpr auto merge_runs(
            node_base* left,
            node_base* right,
            size_type n,
            Compare& comp
        ) -> node_base* {
            while (left != right && n != 0 && right != &this->ring) {
                if (comp(value_of(right), value_of(left))) {
                    node_base* const moved = right;
                    right = right->links_.next;
                    --n;
                    this->relink(left, *this, moved, moved, 1);
                } else {
                    left = left->links_.next;
                }
            }

            for (; n != 0 && right != &this->ring; --n) {
                right = right->links_.next;
            }
            return right;
        }

        // Unlinks the nodes from `first` up to `last`, and gives each element
        // to `disposer`, which may destroy it.
        template<typename Disposer>
        constexpr void unlink_range(
            node_base* first,
            node_base* const last,
            Disposer& disposer
        ) {
            while (first != last) {
                node_base* const node = first;
                first = first->links_.next;

                this->join(node->links_.prev, first);
                node->links_ = {};
                --this->count;
                disposer(hook_traits::to_pointer(node));
            }
        }

        // Moves all of `other` to before `position`. Returns the first
        // element moved, or `position` if there are none.
        constexpr auto take(
            const const_iterator position,
            intrusive_circular_list& other
        ) noexcept -> iterator {
            if (other.empty()) {
                return iterator(position.node_);
            }

            node_base* const first = other.ring.head;
            this->relink(
                position.node_,
                other,
                first,
                other.ring.links_.prev,
                other.count
            );
            return iterator(first);
        }

        // Links the elements of `[first, last)` before `position`. Returns
        // the first one, or `position` if there are none. If an iterator
        // throws, the list is unchanged and the elements are unlinked.
        template<typename It, typename Sent>
        constexpr auto insert_from(
            const const_iterator position,
            It first,
            const Sent last
        ) -> iterator {
            intrusive_circular_list added;
            for (; first != last; ++first) {
                added.push_back(static_cast<reference>(*first));
            }
            return this->take(position, added);
        }

        // Removes the elements from `it` on whose position makes `chosen`
        // true, and returns how many. `chosen` may refer to an element, so
        // the removed ones are only disposed of at the end.
        template<typename Chosen, typename Disposer>
        constexpr auto remove_each(
            iterator it,
            Chosen chosen,
            Disposer& disposer
        ) -> size_type {
            intrusive_circular_list removed;
            try {
                while (it != this->end()) {
                    const iterator current = it++;
                    if (chosen(current)) {
                        removed.splice(removed.cend(), *this, current);
                    }
                }
            } catch (...) {
                removed.unlink_range(
                    removed.ring.head,
                    &removed.ring,
                    disposer
                );
                throw;
            }

            const size_type n = removed.size();
            removed.unlink_range(removed.ring.head, &removed.ring, disposer);
            return n;
        }

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr intrusive_circular_list() noexcept : count(0) {}

        // Links the objects of `[first, last)`, without copying them.
        template<detail::intrusive_circular_list::element_iterator<T> InputIt>
        constexpr intrusive_circular_list(InputIt first, InputIt last)
            : intrusive_circular_list() {
            this->insert_from(this->cend(), std::move(first), std::move(last));
        }

        template<detail::intrusive_circular_list::element_range<T> R>
        constexpr intrusive_circular_list(std::from_range_t, R&& range)
            : intrusive_circular_list() {
            this->append_range(std::forward<R>(range));
        }

        // An element can't be in two lists, so lists can't be copied.
        intrusive_circular_list(const intrusive_circular_list&) = delete;

        constexpr intrusive_circular_list(
            intrusive_circular_list&& other
        ) noexcept : intrusive_circular_list() {
            this->swap_nodes(other);
        }

        // ── Destructor ──────────────────────────────────────────────────────
        // Unlinks the elements, which takes linear time.
        constexpr ~intrusive_circular_list() {
            // Checked here because `T` may be incomplete until now.
            static_assert(
                std::derived_from<T, hook_type>,
                "containers::intrusive_circular_list: T must publicly "
                "inherit from intrusive_circular_list_hook<Tag>"
            );
            this->clear();
        }

        // ── Operators ───────────────────────────────────────────────────────
        auto operator=(
            const intrusive_circular_list&
        ) -> intrusive_circular_list& = delete;

        // Unlinks the elements already here, and takes those of `other`.
        constexpr auto operator=(
            intrusive_circular_list&& other
        ) noexcept -> intrusive_circular_list& {
            if (this != std::addressof(other)) {
                this->clear();
                this->swap_nodes(other);
            }
            return *this;
        }

        // ── Static Methods ──────────────────────────────────────────────────
        // The position of `value`, which must be in a list with this `Tag`.
        // Takes constant time.
        [[nodiscard]]
        static constexpr auto iterator_to(
            reference value
        ) noexcept -> iterator {
            return iterator(hook_traits::to_node(value));
        }

        [[nodiscard]]
        static constexpr auto iterator_to(
            const_reference value
        ) noexcept -> const_iterator {
            // A `const_iterator` never writes through its pointer; only a
            // non-const list does.
            return const_iterator(
                hook_traits::to_node(const_cast<reference>(value))
            );
        }

        // ── Methods ─────────────────────────────────────────────────────────
        // Unlinks the elements already here first, so the new ones may be
        // some of the same objects.
        template<detail::intrusive_circular_list::element_iterator<T> InputIt>
        constexpr void assign(InputIt first, InputIt last) {
            this->clear();
            this->insert_from(this->cend(), std::move(first), std::move(last));
        }

        template<detail::intrusive_circular_list::element_range<T> R>
        constexpr void assign_range(R&& range) {
            this->clear();
            this->append_range(std::forward<R>(range));
        }

        [[nodiscard]]
        constexpr auto begin() noexcept -> iterator {
            return iterator(this->ring.head);
        }

        [[nodiscard]]
        constexpr auto begin() const noexcept -> const_iterator {
            return const_iterator(this->ring.head);
        }

        [[nodiscard]]
        constexpr auto cbegin() const noexcept -> const_iterator {
            return this->begin();
        }

        // The position after the last element. Incrementing it goes around to
        // `begin()`.
        [[nodiscard]]
        constexpr auto end() noexcept -> iterator {
            return iterator(&this->ring);
        }

        [[nodiscard]]
        constexpr auto end() const noexcept -> const_iterator {
            // A `const_iterator` never writes through its pointer; only a
            // non-const list does.
            return const_iterator(const_cast<sentinel*>(&this->ring));
        }

        [[nodiscard]]
        constexpr auto cend() const noexcept -> const_iterator {
            return this->end();
        }

        [[nodiscard]]
        constexpr auto rbegin() noexcept -> reverse_iterator {
            return reverse_iterator(this->end());
        }

        [[nodiscard]]
        constexpr auto rbegin() const noexcept -> const_reverse_iterator {
            return const_reverse_iterator(this->end());
        }

        [[nodiscard]]
        constexpr auto crbegin() const noexcept -> const_reverse_iterator {
            return this->rbegin();
        }

        [[nodiscard]]
        constexpr auto rend() noexcept -> reverse_iterator {
            return reverse_iterator(this->begin());
        }

        [[nodiscard]]
        constexpr auto rend() const noexcept -> const_reverse_iterator {
            return const_reverse_iterator(this->begin());
        }

        [[nodiscard]]
        constexpr auto crend() const noexcept -> const_reverse_iterator {
            return this->rend();
        }

        [[nodiscard]]
        constexpr auto empty() const noexcept -> bool {
            return this->count == 0;
        }

        [[nodiscard]]
        constexpr auto size() const noexcept -> size_type {
            return this->count;
        }

        // The most elements that iterator differences can still count.
        [[nodiscard]]
        constexpr auto max_size() const noexcept -> size_type {
            return static_cast<size_type>(
                std::numeric_limits<difference_type>::max()
            ) / sizeof(value_type);
        }

        // Only a non-empty list has a first and a last element.
        [[nodiscard]]
        constexpr auto front() noexcept -> reference {
            return *this->begin();
        }

        [[nodiscard]]
        constexpr auto front() const noexcept -> const_reference {
            return *this->begin();
        }

        [[nodiscard]]
        constexpr auto back() noexcept -> reference {
            return *std::prev(this->end());
        }

        [[nodiscard]]
        constexpr auto back() const noexcept -> const_reference {
            return *std::prev(this->end());
        }

        // Every object inserted must not be in a list with this `Tag` yet.
        constexpr void push_front(reference value) noexcept {
            this->insert(this->cbegin(), value);
        }

        // Inserts the elements at the front, in the order they have in
        // `range`.
        template<detail::intrusive_circular_list::element_range<T> R>
        constexpr void prepend_range(R&& range) {
            this->insert_range(this->cbegin(), std::forward<R>(range));
        }

        // Only a non-empty list has a first element to remove.
        constexpr void pop_front() noexcept {
            this->erase(this->cbegin());
        }

        constexpr void push_back(reference value) noexcept {
            this->insert(this->cend(), value);
        }

        template<detail::intrusive_circular_list::element_range<T> R>
        constexpr void append_range(R&& range) {
            this->insert_range(this->cend(), std::forward<R>(range));
        }

        // Only a non-empty list has a last element to remove.
        constexpr void pop_back() noexcept {
            this->erase(std::prev(this->cend()));
        }

        // Inserting happens just before `position`, and returns the first
        // element inserted, or `position` if there are none.
        constexpr auto insert(
            const const_iterator position,
            reference value
        ) noexcept -> iterator {
            node_base* const node = hook_traits::to_node(value);
            this->join(position.node_->links_.prev, node);
            this->join(node, position.node_);
            ++this->count;
            return iterator(node);
        }

        template<detail::intrusive_circular_list::element_iterator<T> InputIt>
        constexpr auto insert(
            const const_iterator position,
            InputIt first,
            InputIt last
        ) -> iterator {
            return this->insert_from(
                position,
                std::move(first),
                std::move(last)
            );
        }

        template<detail::intrusive_circular_list::element_range<T> R>
        constexpr auto insert_range(
            const const_iterator position,
            R&& range
        ) -> iterator {
            return this->insert_from(
                position,
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        // Removes the element at `position`, which must exist, and returns
        // the one after it.
        constexpr auto erase(
            const const_iterator position
        ) noexcept -> iterator {
            return this->erase(position, std::next(position));
        }

        // Removes the elements of `[first, last)`, and returns `last`.
        constexpr auto erase(
            const const_iterator first,
            const const_iterator last
        ) noexcept -> iterator {
            return this->erase_and_dispose(first, last, keep);
        }

        template<std::invocable<pointer> Disposer>
        constexpr auto erase_and_dispose(
            const const_iterator position,
            Disposer disposer
        ) -> iterator {
            return this->erase_and_dispose(
                position,
                std::next(position),
                std::move(disposer)
            );
        }

        template<std::invocable<pointer> Disposer>
        constexpr auto erase_and_dispose(
            const const_iterator first,
            const const_iterator last,
            Disposer disposer
        ) -> iterator {
            this->unlink_range(first.node_, last.node_, disposer);
            return iterator(last.node_);
        }

        constexpr void swap(intrusive_circular_list& other) noexcept {
            this->swap_nodes(other);
        }

        constexpr void clear() noexcept { this->clear_and_dispose(keep); }

        template<std::invocable<pointer> Disposer>
        constexpr void clear_and_dispose(Disposer disposer) {
            this->unlink_range(this->ring.head, &this->ring, disposer);
        }

        // Splicing moves nodes from `other` to before `position` without
        // copying or moving any element. This first one moves all of `other`,
        // which must be a different list.
        constexpr void splice(
            const const_iterator position,
            intrusive_circular_list& other
        ) noexcept {
            this->take(position, other);
        }

        constexpr void splice(
            const const_iterator position,
            intrusive_circular_list&& other
        ) noexcept {
            this->splice(position, other);
        }

        // Moves only the element at `it`.
        constexpr void splice(
            const const_iterator position,
            intrusive_circular_list& other,
            const const_iterator it
        ) noexcept {
            if (position == it || position == std::next(it)) {
                return;
            }
            this->relink(position.node_, other, it.node_, it.node_, 1);
        }

        constexpr void splice(
            const const_iterator position,
            intrusive_circular_list&& other,
            const const_iterator it
        ) noexcept {
            this->splice(position, other, it);
        }

        // Moves the elements of `[first, last)`. `position` must not be one
        // of them.
        constexpr void splice(
            const const_iterator position,
            intrusive_circular_list& other,
            const const_iterator first,
            const const_iterator last
        ) noexcept {
            if (first == last) {
                return;
            }

            // The sizes only change between different lists. Within one, this
            // must take constant time, so don't count.
            size_type n = 0;
            if (this != std::addressof(other)) {
                n = static_cast<size_type>(std::distance(first, last));
            }
            this->relink(
                position.node_,
                other,
                first.node_,
                last.node_->links_.prev,
                n
            );
        }

        constexpr void splice(
            const const_iterator position,
            intrusive_circular_list&& other,
            const const_iterator first,
            const const_iterator last
        ) noexcept {
            this->splice(position, other, first, last);
        }

        // Removes every element equal to `value`, and returns how many.
        constexpr auto remove(const_reference value) -> size_type {
            return this->remove_and_dispose(value, keep);
        }

        template<std::invocable<pointer> Disposer>
        constexpr auto remove_and_dispose(
            const_reference value,
            Disposer disposer
        ) -> size_type {
            return this->remove_and_dispose_if(
                [&](const_reference element) -> bool {
                    return element == value;
                },
                std::move(disposer)
            );
        }

        // Removes every element for which `pred` is true, and returns how
        // many.
        template<typename Predicate>
        constexpr auto remove_if(Predicate pred) -> size_type {
            return this->remove_and_dispose_if(std::move(pred), keep);
        }

        // If `pred` throws, the elements it chose before that are still
        // removed and disposed of.
        template<typename Predicate, std::invocable<pointer> Disposer>
        constexpr auto remove_and_dispose_if(
            Predicate pred,
            Disposer disposer
        ) -> size_type {
            return this->remove_each(
                this->begin(),
                [&](const iterator it) -> bool {
                    return static_cast<bool>(pred(*it));
                },
                disposer
            );
        }

        // Removes all but the first of each run of equal elements, and
        // returns how many were removed.
        constexpr auto unique() -> size_type {
            return this->unique(std::equal_to<>());
        }

        template<typename BinaryPredicate>
        constexpr auto unique(BinaryPredicate pred) -> size_type {
            return this->unique_and_dispose(std::move(pred), keep);
        }

        template<std::invocable<pointer> Disposer>
        constexpr auto unique_and_dispose(Disposer disposer) -> size_type {
            return this->unique_and_dispose(
                std::equal_to<>(),
                std::move(disposer)
            );
        }

        template<typename BinaryPredicate, std::invocable<pointer> Disposer>
        constexpr auto unique_and_dispose(
            BinaryPredicate pred,
            Disposer disposer
        ) -> size_type {
            if (this->empty()) {
                return 0;
            }

            return this->remove_each(
                std::next(this->begin()),
                [&](const iterator it) -> bool {
                    return static_cast<bool>(pred(*it, *std::prev(it)));
                },
                disposer
            );
        }

        // Moves the elements of `other` into this list, keeping it sorted.
        // Both must already be sorted. Of equal elements, this list's come
        // first.
        constexpr void merge(intrusive_circular_list& other) {
            this->merge(other, std::less<>());
        }

        constexpr void merge(intrusive_circular_list&& other) {
            this->merge(other, std::less<>());
        }

        template<typename Compare>
        constexpr void merge(intrusive_circular_list& other, Compare comp) {
            if (this == std::addressof(other)) {
                return;
            }

            iterator it = this->begin();
            while (it != this->end() && !other.empty()) {
                if (comp(other.front(), *it)) {
                    this->splice(it, other, other.begin());
                } else {
                    ++it;
                }
            }
            this->splice(this->cend(), other);
        }

        template<typename Compare>
        constexpr void merge(intrusive_circular_list&& other, Compare comp) {
            this->merge(other, std::move(comp));
        }

        // Sorts by changing only the links, and keeps equal elements in order.
        constexpr void sort() { this->sort(std::less<>()); }

        template<typename Compare>
        constexpr void sort(Compare comp) {
            // Merge neighbouring runs of 1 node, then 2, then 4, until a
            // single run holds the whole list.
            for (size_type width = 1; width < this->count; width *= 2) {
                node_base* left = this->ring.head;
                while (left != &this->ring) {
                    node_base* right = left;
                    for (
                        size_type i = 0;
                        i < width && right != &this->ring;
                        ++i
                    ) {
                        right = right->links_.next;
                    }
                    left = this->merge_runs(left, right, width, comp);
                }
            }
        }

        constexpr void reverse() noexcept {
            // Take each node in turn and put it at the front.
            node_base* node = this->ring.head;
            while (node != &this->ring) {
                node_base* const next = node->links_.next;
                if (node != this->ring.head) {
                    this->relink(this->ring.head, *this, node, node, 1);
                }
                node = next;
            }
        }

        // Makes element `k` the first, moving the ones before it to the end
        // in the same order. Wraps, so rotating by the number of elements
        // changes nothing. Iterators stay valid. Takes linear time, but never
        // visits more than half of the list.
        constexpr void rotate_left(size_type k = 1) noexcept {
            if (this->empty()) {
                return;
            }

            k %= this->count;
            if (k == 0) {
                return;
            }

            // Reach element `k` from whichever end is nearer.
            node_base* first = &this->ring;
            if (k <= this->count / 2) {
                first = this->ring.head;
                for (; k != 0; --k) {
                    first = first->links_.next;
                }
            } else {
                for (; k != this->count; ++k) {
                    first = first->links_.prev;
                }
            }

            this->relink(
                this->ring.head,
                *this,
                first,
                this->ring.links_.prev,
                0
            );
        }

        // Moves the last `k` elements to the front, in the same order: the
        // first element becomes element `k`. Wraps and keeps iterators valid
        // as `rotate_left()` does.
        constexpr void rotate_right(const size_type k = 1) noexcept {
            if (!this->empty()) {
                this->rotate_left(this->count - k % this->count);
            }
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    // These give a list with the default tag.
    template<detail::intrusive_circular_list::mutable_lvalue_iterator InputIt>
    intrusive_circular_list(InputIt, InputIt)
        -> intrusive_circular_list<std::iter_value_t<InputIt>>;

    template<std::ranges::input_range R>
    requires detail::intrusive_circular_list::mutable_lvalue_iterator<
        std::ranges::iterator_t<R>
    >
    intrusive_circular_list(std::from_range_t, R&&)
        -> intrusive_circular_list<std::ranges::range_value_t<R>>;

    // ── Operators ───────────────────────────────────────────────────────────
    template<typename T, typename Tag>
    requires std::equality_comparable<T>
    [[nodiscard]]
    constexpr auto operator==(
        const intrusive_circular_list<T, Tag>& lhs,
        const intrusive_circular_list<T, Tag>& rhs
    ) -> bool {
        return lhs.size() == rhs.size() &&
            std::equal(lhs.begin(), lhs.end(), rhs.begin());
    }

    // Compares element by element. Elements are ordered with `<=>` when they
    // have it, and otherwise with `<`.
    template<typename T, typename Tag>
    requires requires(const T& value) {
        { value < value } -> std::convertible_to<bool>;
    }
    [[nodiscard]]
    constexpr auto operator<=>(
        const intrusive_circular_list<T, Tag>& lhs,
        const intrusive_circular_list<T, Tag>& rhs
    ) {
        return std::lexicographical_compare_three_way(
            lhs.begin(),
            lhs.end(),
            rhs.begin(),
            rhs.end(),
            detail::synth_three_way
        );
    }

    // ── Functions ───────────────────────────────────────────────────────────
    template<typename T, typename Tag>
    constexpr void swap(
        intrusive_circular_list<T, Tag>& lhs,
        intrusive_circular_list<T, Tag>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }

    // Removes every element equal to `value`, and returns how many.
    template<typename T, typename Tag, typename U = T>
    constexpr auto erase(
        intrusive_circular_list<T, Tag>& container,
        const U& value
    ) -> typename intrusive_circular_list<T, Tag>::size_type {
        return container.remove_if([&](const auto& element) -> bool {
            return element == value;
        });
    }

    // Removes every element for which `pred` is true, and returns how many.
    template<typename T, typename Tag, typename Predicate>
    constexpr auto erase_if(
        intrusive_circular_list<T, Tag>& container,
        Predicate pred
    ) -> typename intrusive_circular_list<T, Tag>::size_type {
        return container.remove_if(std::move(pred));
    }
} // namespace containers

#endif // #ifndef CONTAINERS_INTRUSIVE_CIRCULAR_LIST_HPP
