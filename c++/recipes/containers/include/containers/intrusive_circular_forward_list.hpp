#ifndef CONTAINERS_INTRUSIVE_CIRCULAR_FORWARD_LIST_HPP
#define CONTAINERS_INTRUSIVE_CIRCULAR_FORWARD_LIST_HPP

// ISO C Includes
#include <cassert>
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
#include "containers/detail/intrusive_circular_forward_list/concepts.hpp"
#include "containers/detail/intrusive_circular_forward_list/const_iterator.hpp"
#include "containers/detail/intrusive_circular_forward_list/iterator.hpp"
#include "containers/detail/intrusive_circular_forward_list/node_base.hpp"
#include "containers/detail/intrusive_circular_forward_list/node_traits.hpp"
#include "containers/detail/intrusive_circular_forward_list/sentinel.hpp"
#include "containers/detail/synth_three_way_fn.hpp"
#include "containers/intrusive_circular_forward_list_hook.hpp"

namespace containers {
    // ── `class intrusive_circular_forward_list` Definition ──────────────────
    // A singly linked list whose last element leads back to its first, and
    // which links objects that already exist instead of storing copies of
    // them. `T` must publicly inherit
    // `intrusive_circular_forward_list_hook<Tag>`, which holds the link.
    //
    // The list never allocates, copies, moves or destroys an element. Whoever
    // owns an element must keep it alive and in place while it is in the list.
    // Removing an element, or destroying the list, only unlinks it. The
    // `*_and_dispose` methods also hand each element removed to a disposer,
    // which may destroy it: `list.clear_and_dispose(std::default_delete<T>())`
    // deletes elements made with `new`. A disposer takes a `T*` and must not
    // throw.
    //
    // An element can be in only one list per tag, so only an unlinked one can
    // be inserted. Debug builds assert this. For the same reason, a list can
    // be moved but not copied.
    //
    // Otherwise it has the interface of `circular_forward_list`, without what
    // would have to make elements. Being circular, `back()`, `push_back()` and
    // `splice_after()` of a whole list take constant time, `rotate_left()` and
    // `rotate_right()` move the start of the list, and incrementing `end()`
    // gives `begin()`. Each lap passes `end()` once, so range-based `for` and
    // algorithms stop there as usual.
    template<typename T, typename Tag = void>
    class intrusive_circular_forward_list {
        static_assert(
            std::is_same_v<T, std::remove_cv_t<T>>,
            "containers::intrusive_circular_forward_list: "
            "T must not be const or volatile"
        );

    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        using hook_type = intrusive_circular_forward_list_hook<Tag>;

        using size_type = std::size_t;

        using difference_type = std::ptrdiff_t;

        using reference = value_type&;

        using const_reference = const value_type&;

        using pointer = value_type*;

        using const_pointer = const value_type*;

        using iterator =
            detail::intrusive_circular_forward_list::iterator<T, Tag>;

        using const_iterator =
            detail::intrusive_circular_forward_list::const_iterator<T, Tag>;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using node_base = detail::intrusive_circular_forward_list::node_base;

        using sentinel = detail::intrusive_circular_forward_list::sentinel;

        using node_traits =
            detail::intrusive_circular_forward_list::node_traits<T, Tag>;

        // ── `struct null_disposer` Definition ───────────────────────────────
        // Leaves the elements removed to their owner.
        struct null_disposer {
            // ── Operators ───────────────────────────────────────────────────
            constexpr void operator()(const pointer) const noexcept {}
        };

        // ── `struct discard_pile` Definition ────────────────────────────────
        // Collects the elements that a predicate picks, and disposes of them
        // at the end, also if the predicate throws. Until then they stay
        // alive, as the predicate may refer to one.
        template<typename Disposer>
        struct discard_pile {
            // ── Fields ──────────────────────────────────────────────────────
            intrusive_circular_forward_list elements;

            Disposer& disposer;

            size_type count = 0;

            // ── Constructors ────────────────────────────────────────────────
            explicit constexpr discard_pile(
                Disposer& disposer
            ) noexcept : disposer(disposer) {}

            constexpr discard_pile(const struct discard_pile&) = delete;

            // ── Destructor ──────────────────────────────────────────────────
            constexpr ~discard_pile() noexcept {
                this->elements.dispose_after(
                    &this->elements.ring.head,
                    this->elements.tail,
                    this->disposer
                );
            }

            // ── Operators ───────────────────────────────────────────────────
            constexpr auto operator=(
                const struct discard_pile&
            ) -> struct discard_pile& = delete;

            // ── Methods ─────────────────────────────────────────────────────
            // Takes the element after `prev` out of `list`.
            constexpr void take_after(
                intrusive_circular_forward_list& list,
                node_base* const prev
            ) noexcept {
                this->elements.relink_after(this->elements.tail, list, prev);
                ++this->count;
            }
        };

        // ── Fields ──────────────────────────────────────────────────────────
        // Comes after the last element, and before the first one.
        sentinel ring;

        // The last element's node, or `ring.head` if there are no elements.
        // Its `next` is always `ring`.
        node_base* tail;

        // ── Static Methods (Private) ────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto value_of(
            node_base* const node
        ) noexcept -> reference {
            return node_traits::to_element(node);
        }

        // The node of an element that is about to be linked.
        [[nodiscard]]
        static constexpr auto unlinked_node(
            reference element
        ) noexcept -> node_base* {
            node_base* const node = node_traits::to_node(element);
            assert(!node->links_.has_next());
            return node;
        }

        // ── Methods (Private) ───────────────────────────────────────────────
        // Forgets all nodes without unlinking them.
        constexpr void reset() noexcept {
            this->ring.head.links_.next = &this->ring;
            this->tail = &this->ring.head;
        }

        // Links the nodes from `first` to `last`, both included and already
        // linked to each other, in just after `where`.
        constexpr void link_after(
            node_base* const where,
            node_base* const first,
            node_base* const last
        ) noexcept {
            last->links_.next = std::exchange(where->links_.next, first);
            if (this->tail == where) {
                this->tail = last;
            }
        }

        // Unlinks the nodes after `where` up to and including `last`. They
        // stay linked to each other. Returns the first one.
        constexpr auto unlink_after(
            node_base* const where,
            node_base* const last
        ) noexcept -> node_base* {
            if (this->tail == last) {
                this->tail = where;
            }
            return std::exchange(where->links_.next, last->links_.next);
        }

        // Moves the node after `from`, which is in `other`, to just after
        // `to`, which must not be the node moved. `other` may be this list.
        constexpr void relink_after(
            node_base* const to,
            intrusive_circular_forward_list& other,
            node_base* const from
        ) noexcept {
            node_base* const moved = from->links_.next;
            other.unlink_after(from, moved);
            this->link_after(to, moved, moved);
        }

        // The last node before `stop`, searching from `where`. Returns `where`
        // if nothing lies between the two, or they are the same.
        [[nodiscard]]
        constexpr auto last_before(
            node_base* where,
            node_base* const stop
        ) noexcept -> node_base* {
            if (stop == &this->ring) {
                return this->tail;
            }

            if (where != stop) {
                while (where->links_.next != stop) {
                    where = where->links_.next;
                }
            }
            return where;
        }

        // Moves all of `other`, which must not be this list, to just after
        // `where`. Returns the last node moved, or `where` if there are none.
        constexpr auto take_after(
            node_base* const where,
            intrusive_circular_forward_list& other
        ) noexcept -> node_base* {
            if (other.empty()) {
                return where;
            }

            node_base* const first = other.ring.head.links_.next;
            node_base* const last = other.tail;
            other.reset();
            this->link_after(where, first, last);
            return last;
        }

        // Exchanges all nodes with `other`. The two sentinels stay where they
        // are, so each ring is closed again around its new one.
        constexpr void swap_nodes(
            intrusive_circular_forward_list& other
        ) noexcept {
            using std::swap;
            const bool was_empty = this->empty();
            const bool other_was_empty = other.empty();
            swap(this->ring.head.links_.next, other.ring.head.links_.next);
            swap(this->tail, other.tail);

            if (other_was_empty) {
                this->reset();
            } else {
                this->tail->links_.next = &this->ring;
            }

            if (was_empty) {
                other.reset();
            } else {
                other.tail->links_.next = &other.ring;
            }
        }

        // Merges two neighbouring sorted runs: the one from after `prev` up
        // to and including `mid`, and the one of at most `count` nodes after
        // `mid`. Returns the last node of the merged run. Every node stays
        // linked throughout, so none is lost if `comp` throws.
        template<typename Compare>
        constexpr auto merge_runs(
            node_base* prev,
            node_base* mid,
            size_type count,
            Compare& comp
        ) -> node_base* {
            while (prev != mid && count != 0 && mid != this->tail) {
                if (
                    comp(
                        value_of(mid->links_.next),
                        value_of(prev->links_.next)
                    )
                ) {
                    this->relink_after(prev, *this, mid);
                    --count;
                }
                prev = prev->links_.next;
            }

            for (; count != 0 && mid != this->tail; --count) {
                mid = mid->links_.next;
            }
            return mid;
        }

        // Removes the nodes after `where` up to and including `last`, which
        // may be `where` itself to remove none, and disposes of their
        // elements. Each is already unlinked when the disposer gets it.
        template<typename Disposer>
        constexpr void dispose_after(
            node_base* const where,
            node_base* const last,
            Disposer& disposer
        ) noexcept {
            if (where == last) {
                return;
            }

            node_base* const stop = last->links_.next;
            node_base* current = this->unlink_after(where, last);
            while (current != stop) {
                node_base* const removed = current;
                current = std::exchange(removed->links_.next, nullptr);
                disposer(std::addressof(value_of(removed)));
            }
        }

        // The same, but leaves the elements to their owner.
        constexpr void release_after(
            node_base* const where,
            node_base* const last
        ) noexcept {
            null_disposer disposer;
            this->dispose_after(where, last, disposer);
        }

        // Links the elements of `[first, last)` at the end, one by one.
        template<typename It, typename Sent>
        constexpr void append_from(It first, const Sent last) {
            for (; first != last; ++first) {
                this->push_back(*first);
            }
        }

        // Links the elements of `[first, last)` after `where`. Returns the
        // last one, or `where` if there are none. They go in only once all are
        // linked to each other, so if an iterator throws, the list is
        // unchanged.
        template<typename It, typename Sent>
        constexpr auto insert_from(
            node_base* const where,
            It first,
            const Sent last
        ) -> node_base* {
            intrusive_circular_forward_list added;
            added.append_from(std::move(first), last);
            return this->take_after(where, added);
        }

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr intrusive_circular_forward_list() noexcept
            : tail(&this->ring.head) {}

        // Links the objects that the iterators refer to, which must outlive
        // their stay in the list.
        template<
            detail::intrusive_circular_forward_list::element_iterator<T>
                InputIt
        >
        constexpr intrusive_circular_forward_list(InputIt first, InputIt last)
            : intrusive_circular_forward_list() {
            this->append_from(std::move(first), std::move(last));
        }

        template<detail::intrusive_circular_forward_list::element_range<T> R>
        constexpr intrusive_circular_forward_list(std::from_range_t, R&& range)
            : intrusive_circular_forward_list() {
            this->append_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        constexpr intrusive_circular_forward_list(
            const intrusive_circular_forward_list&
        ) = delete;

        // Takes `other`'s elements, leaving it empty.
        constexpr intrusive_circular_forward_list(
            intrusive_circular_forward_list&& other
        ) noexcept : intrusive_circular_forward_list() {
            this->take_after(this->tail, other);
        }

        // ── Destructor ──────────────────────────────────────────────────────
        // Unlinks the elements, which takes linear time.
        constexpr ~intrusive_circular_forward_list() { this->clear(); }

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const intrusive_circular_forward_list&
        ) -> intrusive_circular_forward_list& = delete;

        // Unlinks the old elements and takes `other`'s, leaving it empty.
        constexpr auto operator=(
            intrusive_circular_forward_list&& other
        ) noexcept -> intrusive_circular_forward_list& {
            if (this != std::addressof(other)) {
                this->clear();
                this->take_after(this->tail, other);
            }
            return *this;
        }

        // ── Static Methods ──────────────────────────────────────────────────
        // The position of `element`, which must be in a list with this tag.
        // Takes constant time.
        [[nodiscard]]
        static constexpr auto iterator_to(
            reference element
        ) noexcept -> iterator {
            node_base* const node = node_traits::to_node(element);
            assert(node->links_.has_next());
            return iterator(node);
        }

        [[nodiscard]]
        static constexpr auto iterator_to(
            const_reference element
        ) noexcept -> const_iterator {
            // A `const_iterator` never writes through its pointer; only a
            // non-const list does.
            return iterator_to(const_cast<reference>(element));
        }

        // ── Methods ─────────────────────────────────────────────────────────
        // Unlinks the old elements before linking the new ones, so the two may
        // overlap: this can reorder a list. The range itself must not depend
        // on the links of this list. If an iterator throws, the list keeps the
        // elements linked so far.
        template<
            detail::intrusive_circular_forward_list::element_iterator<T>
                InputIt
        >
        constexpr void assign(InputIt first, InputIt last) {
            this->clear();
            this->append_from(std::move(first), std::move(last));
        }

        template<detail::intrusive_circular_forward_list::element_range<T> R>
        constexpr void assign_range(R&& range) {
            this->clear();
            this->append_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        // The position before the first element. It can't be dereferenced,
        // but elements can be inserted, erased or spliced after it.
        [[nodiscard]]
        constexpr auto before_begin() noexcept -> iterator {
            return iterator(&this->ring.head);
        }

        [[nodiscard]]
        constexpr auto before_begin() const noexcept -> const_iterator {
            return const_iterator(
                const_cast<node_base*>(&this->ring.head)
            );
        }

        [[nodiscard]]
        constexpr auto cbefore_begin() const noexcept -> const_iterator {
            return this->before_begin();
        }

        [[nodiscard]]
        constexpr auto begin() noexcept -> iterator {
            return iterator(this->ring.head.links_.next);
        }

        [[nodiscard]]
        constexpr auto begin() const noexcept -> const_iterator {
            return const_iterator(this->ring.head.links_.next);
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
            return const_iterator(const_cast<sentinel*>(&this->ring));
        }

        [[nodiscard]]
        constexpr auto cend() const noexcept -> const_iterator {
            return this->end();
        }

        [[nodiscard]]
        constexpr auto empty() const noexcept -> bool {
            return this->tail == &this->ring.head;
        }

        // The most elements that iterator differences can still count.
        [[nodiscard]]
        constexpr auto max_size() const noexcept -> size_type {
            return static_cast<size_type>(
                std::numeric_limits<difference_type>::max()
            ) / sizeof(value_type);
        }

        // Only a non-empty list has a first element.
        [[nodiscard]]
        constexpr auto front() noexcept -> reference {
            return *this->begin();
        }

        [[nodiscard]]
        constexpr auto front() const noexcept -> const_reference {
            return *this->begin();
        }

        // Only a non-empty list has a last element.
        [[nodiscard]]
        constexpr auto back() noexcept -> reference {
            return value_of(this->tail);
        }

        [[nodiscard]]
        constexpr auto back() const noexcept -> const_reference {
            return value_of(this->tail);
        }

        constexpr void push_front(reference element) noexcept {
            this->insert_after(this->cbefore_begin(), element);
        }

        // Links the elements at the front, in the order they have in `range`.
        template<detail::intrusive_circular_forward_list::element_range<T> R>
        constexpr void prepend_range(R&& range) {
            this->insert_range_after(
                this->cbefore_begin(),
                std::forward<R>(range)
            );
        }

        // Only a non-empty list has a first element to remove.
        constexpr void pop_front() noexcept {
            this->erase_after(this->cbefore_begin());
        }

        template<typename Disposer>
        constexpr void pop_front_and_dispose(Disposer disposer) noexcept {
            this->erase_after_and_dispose(
                this->cbefore_begin(),
                std::move(disposer)
            );
        }

        // Unlike `std::forward_list`, elements can also be added at the end,
        // in constant time each.
        constexpr void push_back(reference element) noexcept {
            node_base* const added = unlinked_node(element);
            this->link_after(this->tail, added, added);
        }

        template<detail::intrusive_circular_forward_list::element_range<T> R>
        constexpr void append_range(R&& range) {
            this->insert_from(
                this->tail,
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        // The `*_after` methods act just after `position`, which may be
        // `before_begin()` but not `end()`. Those that insert return the last
        // element inserted, or `position` if there are none.
        constexpr auto insert_after(
            const const_iterator position,
            reference element
        ) noexcept -> iterator {
            node_base* const added = unlinked_node(element);
            this->link_after(position.node_, added, added);
            return iterator(added);
        }

        template<
            detail::intrusive_circular_forward_list::element_iterator<T>
                InputIt
        >
        constexpr auto insert_after(
            const const_iterator position,
            InputIt first,
            InputIt last
        ) -> iterator {
            return iterator(
                this->insert_from(
                    position.node_,
                    std::move(first),
                    std::move(last)
                )
            );
        }

        template<detail::intrusive_circular_forward_list::element_range<T> R>
        constexpr auto insert_range_after(
            const const_iterator position,
            R&& range
        ) -> iterator {
            return iterator(
                this->insert_from(
                    position.node_,
                    std::ranges::begin(range),
                    std::ranges::end(range)
                )
            );
        }

        // Removes the element after `position`, which must exist, and returns
        // the one after it.
        constexpr auto erase_after(
            const const_iterator position
        ) noexcept -> iterator {
            return this->erase_after_and_dispose(position, null_disposer());
        }

        // Removes the elements between `position` and `last`, but neither of
        // those two, and returns `last`.
        constexpr auto erase_after(
            const const_iterator position,
            const const_iterator last
        ) noexcept -> iterator {
            return this->erase_after_and_dispose(
                position,
                last,
                null_disposer()
            );
        }

        template<typename Disposer>
        constexpr auto erase_after_and_dispose(
            const const_iterator position,
            Disposer disposer
        ) noexcept -> iterator {
            this->dispose_after(
                position.node_,
                position.node_->links_.next,
                disposer
            );
            return iterator(position.node_->links_.next);
        }

        template<typename Disposer>
        constexpr auto erase_after_and_dispose(
            const const_iterator position,
            const const_iterator last,
            Disposer disposer
        ) noexcept -> iterator {
            this->dispose_after(
                position.node_,
                this->last_before(position.node_, last.node_),
                disposer
            );
            return iterator(last.node_);
        }

        // Iterators stay valid, and refer into the other list afterwards,
        // except `before_begin()` and `end()`.
        constexpr void swap(intrusive_circular_forward_list& other) noexcept {
            this->swap_nodes(other);
        }

        // Unlinks every element, which takes linear time.
        constexpr void clear() noexcept {
            this->release_after(&this->ring.head, this->tail);
        }

        template<typename Disposer>
        constexpr void clear_and_dispose(Disposer disposer) noexcept {
            this->dispose_after(&this->ring.head, this->tail, disposer);
        }

        // Splicing moves elements from `other` into this list. Splicing a
        // whole list, which must not be this one, takes constant time.
        constexpr void splice_after(
            const const_iterator position,
            intrusive_circular_forward_list& other
        ) noexcept {
            this->take_after(position.node_, other);
        }

        constexpr void splice_after(
            const const_iterator position,
            intrusive_circular_forward_list&& other
        ) noexcept {
            this->splice_after(position, other);
        }

        // Moves only the element after `it`.
        constexpr void splice_after(
            const const_iterator position,
            intrusive_circular_forward_list& other,
            const const_iterator it
        ) noexcept {
            if (position == it || position.node_ == it.node_->links_.next) {
                return;
            }
            this->relink_after(position.node_, other, it.node_);
        }

        constexpr void splice_after(
            const const_iterator position,
            intrusive_circular_forward_list&& other,
            const const_iterator it
        ) noexcept {
            this->splice_after(position, other, it);
        }

        // Moves the elements between `first` and `last`, but neither of those
        // two. `position` must not be one of the elements moved.
        constexpr void splice_after(
            const const_iterator position,
            intrusive_circular_forward_list& other,
            const const_iterator first,
            const const_iterator last
        ) noexcept {
            node_base* const moved_last = other.last_before(
                first.node_,
                last.node_
            );
            if (moved_last == first.node_) {
                return;
            }

            // Unlink before linking, as `position` may be `first` or `last`.
            node_base* const moved_first = other.unlink_after(
                first.node_,
                moved_last
            );
            this->link_after(position.node_, moved_first, moved_last);
        }

        constexpr void splice_after(
            const const_iterator position,
            intrusive_circular_forward_list&& other,
            const const_iterator first,
            const const_iterator last
        ) noexcept {
            this->splice_after(position, other, first, last);
        }

        // Removes every element equal to `value`, which may itself be one of
        // them, and returns how many.
        constexpr auto remove(const_reference value) -> size_type {
            return this->remove_and_dispose(value, null_disposer());
        }

        template<typename Disposer>
        constexpr auto remove_and_dispose(
            const_reference value,
            Disposer disposer
        ) -> size_type {
            return this->remove_if_and_dispose(
                [&](const_reference element) -> bool {
                    return element == value;
                },
                std::move(disposer)
            );
        }

        // Removes every element for which `pred` is true, and returns how
        // many. If `pred` throws, those it already picked are still removed.
        template<typename Predicate>
        constexpr auto remove_if(Predicate pred) -> size_type {
            return this->remove_if_and_dispose(
                std::move(pred),
                null_disposer()
            );
        }

        template<typename Predicate, typename Disposer>
        constexpr auto remove_if_and_dispose(
            Predicate pred,
            Disposer disposer
        ) -> size_type {
            discard_pile<Disposer> removed(disposer);
            node_base* prev = &this->ring.head;
            while (prev != this->tail) {
                if (pred(value_of(prev->links_.next))) {
                    removed.take_after(*this, prev);
                } else {
                    prev = prev->links_.next;
                }
            }
            return removed.count;
        }

        // Removes all but the first of each run of equal elements, and
        // returns how many were removed.
        constexpr auto unique() -> size_type {
            return this->unique(std::equal_to<>());
        }

        template<typename BinaryPredicate>
        constexpr auto unique(BinaryPredicate pred) -> size_type {
            return this->unique_and_dispose(std::move(pred), null_disposer());
        }

        template<typename Disposer>
        constexpr auto unique_and_dispose(Disposer disposer) -> size_type {
            return this->unique_and_dispose(
                std::equal_to<>(),
                std::move(disposer)
            );
        }

        template<typename BinaryPredicate, typename Disposer>
        constexpr auto unique_and_dispose(
            BinaryPredicate pred,
            Disposer disposer
        ) -> size_type {
            if (this->empty()) {
                return 0;
            }

            discard_pile<Disposer> removed(disposer);
            node_base* prev = this->ring.head.links_.next;
            while (prev != this->tail) {
                if (pred(value_of(prev->links_.next), value_of(prev))) {
                    removed.take_after(*this, prev);
                } else {
                    prev = prev->links_.next;
                }
            }
            return removed.count;
        }

        // Moves the elements of `other` into this list, keeping it sorted.
        // Both must already be sorted. Of equal elements, this list's come
        // first. If `comp` throws, every element is still in one of the two.
        constexpr void merge(intrusive_circular_forward_list& other) {
            this->merge(other, std::less<>());
        }

        constexpr void merge(intrusive_circular_forward_list&& other) {
            this->merge(other, std::less<>());
        }

        template<typename Compare>
        constexpr void merge(
            intrusive_circular_forward_list& other,
            Compare comp
        ) {
            if (this == std::addressof(other)) {
                return;
            }

            node_base* prev = &this->ring.head;
            while (prev != this->tail && !other.empty()) {
                if (
                    comp(
                        value_of(other.ring.head.links_.next),
                        value_of(prev->links_.next)
                    )
                ) {
                    this->relink_after(prev, other, &other.ring.head);
                }
                prev = prev->links_.next;
            }

            this->take_after(this->tail, other);
        }

        template<typename Compare>
        constexpr void merge(
            intrusive_circular_forward_list&& other,
            Compare comp
        ) {
            this->merge(other, std::move(comp));
        }

        // Sorts by changing links only, and keeps equal elements in order. If
        // `comp` throws, the list keeps all its elements in some order.
        constexpr void sort() { this->sort(std::less<>()); }

        template<typename Compare>
        constexpr void sort(Compare comp) {
            // Merge neighbouring runs of 1 node, then 2, then 4, until a
            // single run holds the whole list.
            bool merged = true;
            for (size_type width = 1; merged; width *= 2) {
                merged = false;
                node_base* prev = &this->ring.head;
                while (prev != this->tail) {
                    node_base* mid = prev;
                    for (
                        size_type i = 0;
                        i < width && mid != this->tail;
                        ++i
                    ) {
                        mid = mid->links_.next;
                    }

                    if (mid == this->tail) {
                        break;
                    }
                    prev = this->merge_runs(prev, mid, width, comp);
                    merged = true;
                }
            }
        }

        constexpr void reverse() noexcept {
            node_base* current = this->ring.head.links_.next;
            this->reset();
            while (current != &this->ring) {
                node_base* const next = current->links_.next;
                this->link_after(&this->ring.head, current, current);
                current = next;
            }
        }

        // Makes element `k` the first, moving the ones before it to the end
        // in the same order. Wraps, so rotating by the number of elements
        // changes nothing. Iterators stay valid. Takes linear time, but never
        // visits more than two laps of the list.
        constexpr void rotate_left(size_type k = 1) noexcept {
            node_base* prev = &this->ring.head;
            size_type n = 0;
            for (; n != k && prev != this->tail; ++n) {
                prev = prev->links_.next;
            }

            if (n == 0) {
                return;
            }

            // Reached the end first, so `n` is the number of elements. Start
            // over with only the part of `k` that isn't whole laps.
            if (n != k) {
                prev = &this->ring.head;
                for (k %= n; k != 0; --k) {
                    prev = prev->links_.next;
                }
            }

            if (prev != &this->ring.head && prev != this->tail) {
                node_base* const last = this->tail;
                node_base* const first = this->unlink_after(prev, last);
                this->link_after(&this->ring.head, first, last);
            }
        }

        // Moves the last `k` elements to the front, in the same order: the
        // first element becomes element `k`. Wraps and keeps iterators valid
        // as `rotate_left()` does.
        constexpr void rotate_right(const size_type k = 1) noexcept {
            if (this->empty()) {
                return;
            }

            const auto n = static_cast<size_type>(
                std::ranges::distance(*this)
            );
            this->rotate_left(n - k % n);
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    // These give a list with the default tag.
    template<std::input_iterator InputIt>
    intrusive_circular_forward_list(InputIt, InputIt)
        -> intrusive_circular_forward_list<
            std::remove_reference_t<
                std::unwrap_reference_t<std::iter_value_t<InputIt>>
            >
        >;

    template<std::ranges::input_range R>
    intrusive_circular_forward_list(std::from_range_t, R&&)
        -> intrusive_circular_forward_list<
            std::remove_reference_t<
                std::unwrap_reference_t<std::ranges::range_value_t<R>>
            >
        >;

    // ── Operators ───────────────────────────────────────────────────────────
    template<typename T, typename Tag>
    requires std::equality_comparable<T>
    [[nodiscard]]
    constexpr auto operator==(
        const intrusive_circular_forward_list<T, Tag>& lhs,
        const intrusive_circular_forward_list<T, Tag>& rhs
    ) -> bool {
        return std::equal(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
    }

    // Compares element by element. Elements are ordered with `<=>` when they
    // have it, and otherwise with `<`.
    template<typename T, typename Tag>
    requires requires(const T& value) {
        { value < value } -> std::convertible_to<bool>;
    }
    [[nodiscard]]
    constexpr auto operator<=>(
        const intrusive_circular_forward_list<T, Tag>& lhs,
        const intrusive_circular_forward_list<T, Tag>& rhs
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
        intrusive_circular_forward_list<T, Tag>& lhs,
        intrusive_circular_forward_list<T, Tag>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }

    // Removes every element equal to `value`, and returns how many.
    template<typename T, typename Tag, typename U = T>
    constexpr auto erase(
        intrusive_circular_forward_list<T, Tag>& list,
        const U& value
    ) -> typename intrusive_circular_forward_list<T, Tag>::size_type {
        return list.remove_if([&](const auto& element) -> bool {
            return element == value;
        });
    }

    // Removes every element for which `pred` is true, and returns how many.
    template<typename T, typename Tag, typename Predicate>
    constexpr auto erase_if(
        intrusive_circular_forward_list<T, Tag>& list,
        Predicate pred
    ) -> typename intrusive_circular_forward_list<T, Tag>::size_type {
        return list.remove_if(std::move(pred));
    }
} // namespace containers

#endif // #ifndef CONTAINERS_INTRUSIVE_CIRCULAR_FORWARD_LIST_HPP
