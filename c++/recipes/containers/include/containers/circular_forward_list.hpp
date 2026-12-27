#ifndef CONTAINERS_CIRCULAR_FORWARD_LIST_HPP
#define CONTAINERS_CIRCULAR_FORWARD_LIST_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <compare>
#include <concepts>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <memory_resource>
#include <ranges>
#include <type_traits>
#include <utility>

// Local Includes
#include "containers/detail/circular_forward_list/concepts.hpp"
#include "containers/detail/circular_forward_list/const_iterator.hpp"
#include "containers/detail/circular_forward_list/iterator.hpp"
#include "containers/detail/circular_forward_list/node.hpp"
#include "containers/detail/circular_forward_list/node_base.hpp"
#include "containers/detail/circular_forward_list/sentinel.hpp"
#include "containers/detail/synth_three_way_fn.hpp"

namespace containers {
    // ── `class circular_forward_list` Definition ────────────────────────────
    // A singly linked list whose last element leads back to its first. It has
    // the whole interface of `std::forward_list<T, Allocator>`, and can
    // replace it.
    //
    // Being circular, it also has what a ring makes cheap: `back()`,
    // `push_back()` and `splice_after()` of a whole list take constant time,
    // `rotate_left()` and `rotate_right()` move the start of the list without
    // touching its elements, and incrementing `end()` gives `begin()`. Each
    // lap passes `end()` once, so range-based `for` and algorithms stop there
    // as usual.
    //
    // New elements are built in a separate list and linked in only once they
    // are all made, so if making one throws, the list is unchanged, and
    // arguments that refer into the list (`list.push_front(list.front())`)
    // stay valid.
    template<typename T, typename Allocator = std::allocator<T>>
    class circular_forward_list {
        static_assert(
            std::is_same_v<typename Allocator::value_type, T>,
            "containers::circular_forward_list: "
            "Allocator::value_type must be T"
        );

    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        using allocator_type = Allocator;

        using size_type = std::size_t;

        using difference_type = std::ptrdiff_t;

        using reference = value_type&;

        using const_reference = const value_type&;

        using pointer = std::allocator_traits<allocator_type>::pointer;

        using const_pointer =
            std::allocator_traits<allocator_type>::const_pointer;

        using iterator = detail::circular_forward_list::iterator<T, Allocator>;

        using const_iterator =
            detail::circular_forward_list::const_iterator<T, Allocator>;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using alloc_traits = std::allocator_traits<allocator_type>;

        using node_base = detail::circular_forward_list::node_base;

        using sentinel = detail::circular_forward_list::sentinel;

        using node_type = detail::circular_forward_list::node<value_type>;

        using node_allocator_type =
            alloc_traits::template rebind_alloc<node_type>;

        using node_alloc_traits = std::allocator_traits<node_allocator_type>;

        using node_pointer = node_alloc_traits::pointer;

        // ── Fields ──────────────────────────────────────────────────────────
        [[no_unique_address]]
        allocator_type alloc;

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
            return static_cast<node_type*>(node)->value;
        }

        // ── Methods (Private) ───────────────────────────────────────────────
        // Forgets all nodes without freeing them.
        constexpr void reset() noexcept {
            this->ring.head.next = &this->ring;
            this->tail = &this->ring.head;
        }

        // Links the nodes from `first` to `last`, both included and already
        // linked to each other, in just after `where`.
        constexpr void link_after(
            node_base* const where,
            node_base* const first,
            node_base* const last
        ) noexcept {
            last->next = std::exchange(where->next, first);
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
            return std::exchange(where->next, last->next);
        }

        // Moves the node after `from`, which is in `other`, to just after
        // `to`, which must not be the node moved. `other` may be this list.
        constexpr void relink_after(
            node_base* const to,
            circular_forward_list& other,
            node_base* const from
        ) noexcept {
            node_base* const moved = from->next;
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
                while (where->next != stop) {
                    where = where->next;
                }
            }
            return where;
        }

        // Moves all of `other`, which must not be this list, to just after
        // `where`. Returns the last node moved, or `where` if there are none.
        constexpr auto take_after(
            node_base* const where,
            circular_forward_list& other
        ) noexcept -> node_base* {
            if (other.empty()) {
                return where;
            }

            node_base* const first = other.ring.head.next;
            node_base* const last = other.tail;
            other.reset();
            this->link_after(where, first, last);
            return last;
        }

        // Exchanges all nodes with `other`, but not the allocators. The two
        // sentinels stay where they are, so each ring is closed again around
        // its new one.
        constexpr void swap_nodes(circular_forward_list& other) noexcept {
            using std::swap;
            const bool was_empty = this->empty();
            const bool other_was_empty = other.empty();
            swap(this->ring.head.next, other.ring.head.next);
            swap(this->tail, other.tail);

            if (other_was_empty) {
                this->reset();
            } else {
                this->tail->next = &this->ring;
            }

            if (was_empty) {
                other.reset();
            } else {
                other.tail->next = &other.ring;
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
                if (comp(value_of(mid->next), value_of(prev->next))) {
                    this->relink_after(prev, *this, mid);
                    --count;
                }
                prev = prev->next;
            }

            for (; count != 0 && mid != this->tail; --count) {
                mid = mid->next;
            }
            return mid;
        }

        // The value is constructed on its own because the allocator must
        // construct elements, but not the nodes that hold them.
        template<typename... Args>
        [[nodiscard]]
        constexpr auto make_node(Args&&... args) -> node_base* {
            node_allocator_type node_alloc(this->alloc);
            const node_pointer p = node_alloc_traits::allocate(node_alloc, 1);
            node_type* const made = std::construct_at(
                std::to_address(p),
                detail::circular_forward_list::deferred_value
            );
            try {
                alloc_traits::construct(
                    this->alloc,
                    std::addressof(made->value),
                    std::forward<Args>(args)...
                );
            } catch (...) {
                node_alloc_traits::deallocate(node_alloc, p, 1);
                throw;
            }
            return made;
        }

        // Destroys the value and frees the node. The node's destructor would
        // destroy the value again, so it isn't run.
        constexpr void free_node(node_base* const node) noexcept {
            auto* const freed = static_cast<node_type*>(node);
            alloc_traits::destroy(this->alloc, std::addressof(freed->value));

            node_allocator_type node_alloc(this->alloc);
            node_alloc_traits::deallocate(
                node_alloc,
                std::pointer_traits<node_pointer>::pointer_to(*freed),
                1
            );
        }

        // Unlinks and frees the nodes after `where` up to and including
        // `last`, which may be `where` itself to free none.
        constexpr void free_after(
            node_base* const where,
            node_base* const last
        ) noexcept {
            if (where == last) {
                return;
            }

            node_base* const stop = last->next;
            node_base* current = this->unlink_after(where, last);
            while (current != stop) {
                this->free_node(std::exchange(current, current->next));
            }
        }

        // Adds the elements of `[first, last)` at the end, one by one.
        template<typename It, typename Sent>
        constexpr void append_from(It first, const Sent last) {
            for (; first != last; ++first) {
                this->emplace_back(*first);
            }
        }

        // Adds `n` elements, each made from `args`, at the end, one by one.
        template<typename... Args>
        constexpr void append_n(size_type n, const Args&... args) {
            for (; n != 0; --n) {
                this->emplace_back(args...);
            }
        }

        // Inserts the elements of `[first, last)` after `where`. Returns the
        // last one, or `where` if there are none.
        template<typename It, typename Sent>
        constexpr auto insert_from(
            node_base* const where,
            It first,
            const Sent last
        ) -> node_base* {
            circular_forward_list added(this->alloc);
            added.append_from(std::move(first), last);
            return this->take_after(where, added);
        }

        // Inserts `n` elements, each made from `args`, after `where`. Returns
        // the last one, or `where` if there are none.
        template<typename... Args>
        constexpr auto insert_n(
            node_base* const where,
            const size_type n,
            const Args&... args
        ) -> node_base* {
            circular_forward_list added(this->alloc);
            added.append_n(n, args...);
            return this->take_after(where, added);
        }

        // Replaces the elements with those of `[first, last)`, reusing the
        // nodes already here.
        template<typename It, typename Sent>
        constexpr void assign_from(It first, const Sent last) {
            node_base* prev = &this->ring.head;
            for (; prev != this->tail && first != last; ++first) {
                value_of(prev->next) = *first;
                prev = prev->next;
            }

            if (prev != this->tail) {
                this->free_after(prev, this->tail);
            } else {
                this->insert_from(prev, std::move(first), last);
            }
        }

        // Resizes to `n` elements, making new ones from `args`.
        template<typename... Args>
        constexpr void resize_with(size_type n, const Args&... args) {
            node_base* prev = &this->ring.head;
            for (; n != 0 && prev != this->tail; --n) {
                prev = prev->next;
            }

            if (n == 0) {
                this->free_after(prev, this->tail);
            } else {
                this->insert_n(prev, n, args...);
            }
        }

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr circular_forward_list() noexcept(noexcept(allocator_type()))
            : circular_forward_list(allocator_type()) {}

        constexpr explicit circular_forward_list(
            const allocator_type& alloc
        ) noexcept : alloc(alloc), tail(&this->ring.head) {}

        // `n` value-initialized elements.
        constexpr explicit circular_forward_list(
            const size_type n,
            const allocator_type& alloc = allocator_type()
        ) : circular_forward_list(alloc) {
            this->append_n(n);
        }

        // `n` copies of `value`.
        constexpr circular_forward_list(
            const size_type n,
            const value_type& value,
            const allocator_type& alloc = allocator_type()
        ) : circular_forward_list(alloc) {
            this->append_n(n, value);
        }

        template<std::input_iterator InputIt>
        constexpr circular_forward_list(
            InputIt first,
            InputIt last,
            const allocator_type& alloc = allocator_type()
        ) : circular_forward_list(alloc) {
            this->append_from(std::move(first), std::move(last));
        }

        template<
            detail::circular_forward_list::container_compatible_range<T> R
        >
        constexpr circular_forward_list(
            std::from_range_t,
            R&& range,
            const allocator_type& alloc = allocator_type()
        ) : circular_forward_list(alloc) {
            this->append_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        constexpr circular_forward_list(
            const std::initializer_list<value_type> values,
            const allocator_type& alloc = allocator_type()
        ) : circular_forward_list(alloc) {
            this->append_from(values.begin(), values.end());
        }

        constexpr circular_forward_list(const circular_forward_list& other)
            : circular_forward_list(
                other,
                alloc_traits::select_on_container_copy_construction(
                    other.alloc
                )
            ) {}

        constexpr circular_forward_list(
            const circular_forward_list& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : circular_forward_list(alloc) {
            this->append_from(other.begin(), other.end());
        }

        constexpr circular_forward_list(
            circular_forward_list&& other
        ) noexcept : alloc(std::move(other.alloc)), tail(&this->ring.head) {
            this->take_after(this->tail, other);
        }

        // Takes `other`'s nodes if `alloc` can free them, and otherwise moves
        // its elements one by one, leaving them moved-from in `other`.
        constexpr circular_forward_list(
            circular_forward_list&& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : circular_forward_list(alloc) {
            if (
                alloc_traits::is_always_equal::value ||
                this->alloc == other.alloc
            ) {
                this->take_after(this->tail, other);
            } else {
                this->append_from(
                    std::make_move_iterator(other.begin()),
                    std::make_move_iterator(other.end())
                );
            }
        }

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~circular_forward_list() { this->clear(); }

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const circular_forward_list& other
        ) -> circular_forward_list& {
            if (this == std::addressof(other)) {
                return *this;
            }

            if constexpr (
                alloc_traits::propagate_on_container_copy_assignment::value
            ) {
                // The old nodes must be freed by the allocator that made
                // them.
                if (
                    !alloc_traits::is_always_equal::value &&
                    this->alloc != other.alloc
                ) {
                    this->clear();
                }
                this->alloc = other.alloc;
            }

            this->assign_from(other.begin(), other.end());
            return *this;
        }

        constexpr auto operator=(circular_forward_list&& other) noexcept(
            alloc_traits::propagate_on_container_move_assignment::value ||
            alloc_traits::is_always_equal::value
        ) -> circular_forward_list& {
            if (this == std::addressof(other)) {
                return *this;
            }

            if constexpr (
                alloc_traits::propagate_on_container_move_assignment::value
            ) {
                this->clear();
                this->alloc = std::move(other.alloc);
                this->take_after(this->tail, other);
            } else if constexpr (alloc_traits::is_always_equal::value) {
                this->clear();
                this->take_after(this->tail, other);
            } else if (this->alloc == other.alloc) {
                this->clear();
                this->take_after(this->tail, other);
            } else {
                // This allocator can't free `other`'s nodes, so move the
                // elements one by one.
                this->assign_from(
                    std::make_move_iterator(other.begin()),
                    std::make_move_iterator(other.end())
                );
            }
            return *this;
        }

        constexpr auto operator=(
            const std::initializer_list<value_type> values
        ) -> circular_forward_list& {
            this->assign_from(values.begin(), values.end());
            return *this;
        }

        // ── Methods ─────────────────────────────────────────────────────────
        constexpr void assign(size_type n, const value_type& value) {
            node_base* prev = &this->ring.head;
            for (; n != 0 && prev != this->tail; --n) {
                value_of(prev->next) = value;
                prev = prev->next;
            }

            // `value` may be an element, so make the new ones before freeing
            // any old ones.
            if (n != 0) {
                this->insert_n(prev, n, value);
            } else {
                this->free_after(prev, this->tail);
            }
        }

        template<std::input_iterator InputIt>
        constexpr void assign(InputIt first, InputIt last) {
            this->assign_from(std::move(first), std::move(last));
        }

        constexpr void assign(const std::initializer_list<value_type> values) {
            this->assign_from(values.begin(), values.end());
        }

        template<
            detail::circular_forward_list::container_compatible_range<T> R
        >
        constexpr void assign_range(R&& range) {
            this->assign_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        [[nodiscard]]
        constexpr auto get_allocator() const noexcept -> allocator_type {
            return this->alloc;
        }

        // The position before the first element. It can't be dereferenced,
        // but elements can be inserted, erased or spliced after it.
        [[nodiscard]]
        constexpr auto before_begin() noexcept -> iterator {
            return iterator(&this->ring.head);
        }

        [[nodiscard]]
        constexpr auto before_begin() const noexcept -> const_iterator {
            // A `const_iterator` never writes through its pointer; only a
            // non-const list does.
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
            return iterator(this->ring.head.next);
        }

        [[nodiscard]]
        constexpr auto begin() const noexcept -> const_iterator {
            return const_iterator(this->ring.head.next);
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

        // The most elements the allocator could provide, and that iterator
        // differences can still count.
        [[nodiscard]]
        constexpr auto max_size() const noexcept -> size_type {
            return std::min<size_type>(
                node_alloc_traits::max_size(node_allocator_type(this->alloc)),
                static_cast<size_type>(
                    std::numeric_limits<difference_type>::max()
                ) / sizeof(node_type)
            );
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

        template<typename... Args>
        constexpr auto emplace_front(Args&&... args) -> reference {
            return *this->emplace_after(
                this->cbefore_begin(),
                std::forward<Args>(args)...
            );
        }

        constexpr void push_front(const value_type& value) {
            this->emplace_front(value);
        }

        constexpr void push_front(value_type&& value) {
            this->emplace_front(std::move(value));
        }

        // Inserts the elements at the front, in the order they have in
        // `range`.
        template<
            detail::circular_forward_list::container_compatible_range<T> R
        >
        constexpr void prepend_range(R&& range) {
            this->insert_from(
                &this->ring.head,
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        // Only a non-empty list has a first element to remove.
        constexpr void pop_front() noexcept {
            this->erase_after(this->cbefore_begin());
        }

        // Unlike `std::forward_list`, elements can also be added at the end,
        // in constant time each.
        template<typename... Args>
        constexpr auto emplace_back(Args&&... args) -> reference {
            node_base* const made = this->make_node(
                std::forward<Args>(args)...
            );
            this->link_after(this->tail, made, made);
            return value_of(made);
        }

        constexpr void push_back(const value_type& value) {
            this->emplace_back(value);
        }

        constexpr void push_back(value_type&& value) {
            this->emplace_back(std::move(value));
        }

        template<
            detail::circular_forward_list::container_compatible_range<T> R
        >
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
        template<typename... Args>
        constexpr auto emplace_after(
            const const_iterator position,
            Args&&... args
        ) -> iterator {
            node_base* const made = this->make_node(
                std::forward<Args>(args)...
            );
            this->link_after(position.node_, made, made);
            return iterator(made);
        }

        constexpr auto insert_after(
            const const_iterator position,
            const value_type& value
        ) -> iterator {
            return this->emplace_after(position, value);
        }

        constexpr auto insert_after(
            const const_iterator position,
            value_type&& value
        ) -> iterator {
            return this->emplace_after(position, std::move(value));
        }

        constexpr auto insert_after(
            const const_iterator position,
            const size_type n,
            const value_type& value
        ) -> iterator {
            return iterator(this->insert_n(position.node_, n, value));
        }

        template<std::input_iterator InputIt>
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

        constexpr auto insert_after(
            const const_iterator position,
            const std::initializer_list<value_type> values
        ) -> iterator {
            return this->insert_after(position, values.begin(), values.end());
        }

        template<
            detail::circular_forward_list::container_compatible_range<T> R
        >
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
            this->free_after(position.node_, position.node_->next);
            return iterator(position.node_->next);
        }

        // Removes the elements between `position` and `last`, but neither of
        // those two, and returns `last`.
        constexpr auto erase_after(
            const const_iterator position,
            const const_iterator last
        ) noexcept -> iterator {
            this->free_after(
                position.node_,
                this->last_before(position.node_, last.node_)
            );
            return iterator(last.node_);
        }

        constexpr void swap(circular_forward_list& other) noexcept(
            alloc_traits::propagate_on_container_swap::value ||
            alloc_traits::is_always_equal::value
        ) {
            using std::swap;
            if constexpr (alloc_traits::propagate_on_container_swap::value) {
                swap(this->alloc, other.alloc);
            }
            this->swap_nodes(other);
        }

        // Grows with value-initialized elements, or shrinks from the end. If
        // growing throws, the list is unchanged.
        constexpr void resize(const size_type n) { this->resize_with(n); }

        constexpr void resize(const size_type n, const value_type& value) {
            this->resize_with(n, value);
        }

        constexpr void clear() noexcept {
            this->free_after(&this->ring.head, this->tail);
        }

        // Splicing moves nodes from `other` without copying or moving their
        // elements, so the two lists' allocators must be equal. Splicing a
        // whole list, which must not be this one, takes constant time.
        constexpr void splice_after(
            const const_iterator position,
            circular_forward_list& other
        ) noexcept {
            this->take_after(position.node_, other);
        }

        constexpr void splice_after(
            const const_iterator position,
            circular_forward_list&& other
        ) noexcept {
            this->splice_after(position, other);
        }

        // Moves only the element after `it`.
        constexpr void splice_after(
            const const_iterator position,
            circular_forward_list& other,
            const const_iterator it
        ) noexcept {
            if (position == it || position.node_ == it.node_->next) {
                return;
            }
            this->relink_after(position.node_, other, it.node_);
        }

        constexpr void splice_after(
            const const_iterator position,
            circular_forward_list&& other,
            const const_iterator it
        ) noexcept {
            this->splice_after(position, other, it);
        }

        // Moves the elements between `first` and `last`, but neither of those
        // two. `position` must not be one of the elements moved.
        constexpr void splice_after(
            const const_iterator position,
            circular_forward_list& other,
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
            circular_forward_list&& other,
            const const_iterator first,
            const const_iterator last
        ) noexcept {
            this->splice_after(position, other, first, last);
        }

        // Removes every element equal to `value`, and returns how many.
        constexpr auto remove(const value_type& value) -> size_type {
            return this->remove_if([&](const value_type& element) -> bool {
                return element == value;
            });
        }

        // Removes every element for which `pred` is true, and returns how
        // many.
        template<typename Predicate>
        constexpr auto remove_if(Predicate pred) -> size_type {
            // `pred` may refer to an element, so only free the removed ones
            // at the end.
            circular_forward_list removed(this->alloc);
            size_type count = 0;
            node_base* prev = &this->ring.head;
            while (prev != this->tail) {
                if (pred(value_of(prev->next))) {
                    removed.relink_after(&removed.ring.head, *this, prev);
                    ++count;
                } else {
                    prev = prev->next;
                }
            }
            return count;
        }

        // Removes all but the first of each run of equal elements, and
        // returns how many were removed.
        constexpr auto unique() -> size_type {
            return this->unique(std::equal_to<>());
        }

        template<typename BinaryPredicate>
        constexpr auto unique(BinaryPredicate pred) -> size_type {
            if (this->empty()) {
                return 0;
            }

            circular_forward_list removed(this->alloc);
            size_type count = 0;
            node_base* prev = this->ring.head.next;
            while (prev != this->tail) {
                if (pred(value_of(prev->next), value_of(prev))) {
                    removed.relink_after(&removed.ring.head, *this, prev);
                    ++count;
                } else {
                    prev = prev->next;
                }
            }
            return count;
        }

        // Moves the nodes of `other` into this list, keeping it sorted. Both
        // must already be sorted, and have equal allocators. Of equal
        // elements, this list's come first.
        constexpr void merge(circular_forward_list& other) {
            this->merge(other, std::less<>());
        }

        constexpr void merge(circular_forward_list&& other) {
            this->merge(other, std::less<>());
        }

        template<typename Compare>
        constexpr void merge(circular_forward_list& other, Compare comp) {
            if (this == std::addressof(other)) {
                return;
            }

            node_base* prev = &this->ring.head;
            while (prev != this->tail && !other.empty()) {
                if (
                    comp(
                        value_of(other.ring.head.next),
                        value_of(prev->next)
                    )
                ) {
                    this->relink_after(prev, other, &other.ring.head);
                }
                prev = prev->next;
            }

            this->take_after(this->tail, other);
        }

        template<typename Compare>
        constexpr void merge(circular_forward_list&& other, Compare comp) {
            this->merge(other, std::move(comp));
        }

        // Sorts without moving any element out of its node, and keeps equal
        // elements in order.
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
                        mid = mid->next;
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
            node_base* current = this->ring.head.next;
            this->reset();
            while (current != &this->ring) {
                node_base* const next = current->next;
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
                prev = prev->next;
            }

            if (n == 0) {
                return;
            }

            // Reached the end first, so `n` is the number of elements. Start
            // over with only the part of `k` that isn't whole laps.
            if (n != k) {
                prev = &this->ring.head;
                for (k %= n; k != 0; --k) {
                    prev = prev->next;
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
    template<
        std::input_iterator InputIt,
        detail::circular_forward_list::allocator_like Alloc =
            std::allocator<std::iter_value_t<InputIt>>
    >
    circular_forward_list(InputIt, InputIt, Alloc = Alloc())
        -> circular_forward_list<std::iter_value_t<InputIt>, Alloc>;

    template<
        std::ranges::input_range R,
        detail::circular_forward_list::allocator_like Alloc =
            std::allocator<std::ranges::range_value_t<R>>
    >
    circular_forward_list(std::from_range_t, R&&, Alloc = Alloc())
        -> circular_forward_list<std::ranges::range_value_t<R>, Alloc>;

    // ── Operators ───────────────────────────────────────────────────────────
    template<typename T, typename Allocator>
    requires std::equality_comparable<T>
    [[nodiscard]]
    constexpr auto operator==(
        const circular_forward_list<T, Allocator>& lhs,
        const circular_forward_list<T, Allocator>& rhs
    ) -> bool {
        return std::equal(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
    }

    // Compares element by element. Elements are ordered with `<=>` when they
    // have it, and otherwise with `<`.
    template<typename T, typename Allocator>
    requires requires(const T& value) {
        { value < value } -> std::convertible_to<bool>;
    }
    [[nodiscard]]
    constexpr auto operator<=>(
        const circular_forward_list<T, Allocator>& lhs,
        const circular_forward_list<T, Allocator>& rhs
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
    template<typename T, typename Allocator>
    constexpr void swap(
        circular_forward_list<T, Allocator>& lhs,
        circular_forward_list<T, Allocator>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }

    // Removes every element equal to `value`, and returns how many.
    template<typename T, typename Allocator, typename U = T>
    constexpr auto erase(
        circular_forward_list<T, Allocator>& list,
        const U& value
    ) -> typename circular_forward_list<T, Allocator>::size_type {
        return list.remove_if([&](const auto& element) -> bool {
            return element == value;
        });
    }

    // Removes every element for which `pred` is true, and returns how many.
    template<typename T, typename Allocator, typename Predicate>
    constexpr auto erase_if(
        circular_forward_list<T, Allocator>& list,
        Predicate pred
    ) -> typename circular_forward_list<T, Allocator>::size_type {
        return list.remove_if(std::move(pred));
    }
} // namespace containers

namespace containers::pmr {
    // ── Type Aliases ────────────────────────────────────────────────────────
    template<typename T>
    using circular_forward_list =
        containers::circular_forward_list<
            T,
            std::pmr::polymorphic_allocator<T>
        >;
} // namespace containers::pmr

#endif // #ifndef CONTAINERS_CIRCULAR_FORWARD_LIST_HPP
