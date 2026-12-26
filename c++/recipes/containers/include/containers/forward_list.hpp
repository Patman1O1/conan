#ifndef CONTAINERS_FORWARD_LIST_HPP
#define CONTAINERS_FORWARD_LIST_HPP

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
#include "containers/detail/forward_list/concepts.hpp"
#include "containers/detail/forward_list/const_iterator.hpp"
#include "containers/detail/forward_list/iterator.hpp"
#include "containers/detail/forward_list/node.hpp"
#include "containers/detail/forward_list/node_base.hpp"
#include "containers/detail/synth_three_way_fn.hpp"

namespace containers {
    // ── `class forward_list` Definition ─────────────────────────────────────
    // A singly linked list, interchangeable with
    // `std::forward_list<T, Allocator>`.
    //
    // New elements are built in a separate chain of nodes and linked in only
    // once they are all made, so if making one throws, the list is unchanged,
    // and arguments that refer into the list
    // (`list.push_front(list.front())`) stay valid.
    template<typename T, typename Allocator = std::allocator<T>>
    class forward_list {
        static_assert(
            std::is_same_v<typename Allocator::value_type, T>,
            "containers::forward_list: Allocator::value_type must be T"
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

        using iterator = detail::forward_list::iterator<T, Allocator>;

        using const_iterator =
            detail::forward_list::const_iterator<T, Allocator>;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using alloc_traits = std::allocator_traits<allocator_type>;

        using node_base = detail::forward_list::node_base;

        using node_type = detail::forward_list::node<value_type>;

        using node_allocator_type =
            alloc_traits::template rebind_alloc<node_type>;

        using node_alloc_traits = std::allocator_traits<node_allocator_type>;

        using node_pointer = node_alloc_traits::pointer;

        // ── Fields ──────────────────────────────────────────────────────────
        [[no_unique_address]]
        allocator_type alloc;

        // Comes before the first element, and holds no value.
        node_base head;

        // ── Static Methods (Private) ────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto value_of(
            node_base* const node
        ) noexcept -> reference {
            return static_cast<node_type*>(node)->value;
        }

        // Moves the node after `from` to just after `to`.
        static constexpr void relink_after(
            node_base* const to,
            node_base* const from
        ) noexcept {
            node_base* const moved = from->next;
            from->next = moved->next;
            moved->next = to->next;
            to->next = moved;
        }

        // Merges two neighbouring sorted runs: the one from after `prev` up
        // to and including `mid`, and the one of at most `count` nodes after
        // `mid`. Returns the last node of the merged run. Every node stays
        // linked throughout, so none is lost if `comp` throws.
        template<typename Compare>
        static constexpr auto merge_runs(
            node_base* prev,
            node_base* mid,
            size_type count,
            Compare& comp
        ) -> node_base* {
            while (prev != mid && count != 0 && mid->next != nullptr) {
                if (comp(value_of(mid->next), value_of(prev->next))) {
                    relink_after(prev, mid);
                    --count;
                }
                prev = prev->next;
            }

            for (; count != 0 && mid->next != nullptr; --count) {
                mid = mid->next;
            }
            return mid;
        }

        // ── Methods (Private) ───────────────────────────────────────────────
        // The value is constructed on its own because the allocator must
        // construct elements, but not the nodes that hold them.
        template<typename... Args>
        [[nodiscard]]
        constexpr auto make_node(Args&&... args) -> node_base* {
            node_allocator_type node_alloc(this->alloc);
            const node_pointer p = node_alloc_traits::allocate(node_alloc, 1);
            node_type* const made = std::construct_at(
                std::to_address(p),
                detail::forward_list::deferred_value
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

        // Unlinks and frees the nodes after `first` and before `last`.
        constexpr void free_between(
            node_base* const first,
            node_base* const last
        ) noexcept {
            node_base* current = std::exchange(first->next, last);
            while (current != last) {
                this->free_node(std::exchange(current, current->next));
            }
        }

        // Adds the elements of `[first, last)` after `tail`, which must be
        // the last node. Returns the new last node.
        template<typename It, typename Sent>
        constexpr auto append_from(
            node_base* tail,
            It first,
            const Sent last
        ) -> node_base* {
            for (; first != last; ++first) {
                tail->next = this->make_node(*first);
                tail = tail->next;
            }
            return tail;
        }

        // Adds `n` elements, each made from `args`, after `tail`, which must
        // be the last node. Returns the new last node.
        template<typename... Args>
        constexpr auto append_n(
            node_base* tail,
            size_type n,
            const Args&... args
        ) -> node_base* {
            for (; n != 0; --n) {
                tail->next = this->make_node(args...);
                tail = tail->next;
            }
            return tail;
        }

        // Moves all of `other`, which must not be empty and whose last node
        // is `tail`, to just after `where`. Returns `tail`.
        static constexpr auto take_after(
            node_base* const where,
            forward_list& other,
            node_base* const tail
        ) noexcept -> node_base* {
            tail->next = where->next;
            where->next = std::exchange(other.head.next, nullptr);
            return tail;
        }

        // Inserts the elements of `[first, last)` after `where`. Returns the
        // last one, or `where` if there are none.
        template<typename It, typename Sent>
        constexpr auto insert_from(
            node_base* const where,
            It first,
            const Sent last
        ) -> node_base* {
            if (first == last) {
                return where;
            }

            forward_list added(this->alloc);
            added.head.next = added.make_node(*first);
            ++first;
            node_base* const tail = added.append_from(
                added.head.next,
                std::move(first),
                last
            );
            return take_after(where, added, tail);
        }

        // Inserts `n` elements, each made from `args`, after `where`. Returns
        // the last one, or `where` if there are none.
        template<typename... Args>
        constexpr auto insert_n(
            node_base* const where,
            const size_type n,
            const Args&... args
        ) -> node_base* {
            if (n == 0) {
                return where;
            }

            forward_list added(this->alloc);
            added.head.next = added.make_node(args...);
            node_base* const tail = added.append_n(
                added.head.next,
                n - 1,
                args...
            );
            return take_after(where, added, tail);
        }

        // Replaces the elements with those of `[first, last)`, reusing the
        // nodes already here.
        template<typename It, typename Sent>
        constexpr void assign_from(It first, const Sent last) {
            node_base* prev = &this->head;
            for (; prev->next != nullptr && first != last; ++first) {
                value_of(prev->next) = *first;
                prev = prev->next;
            }

            if (prev->next != nullptr) {
                this->free_between(prev, nullptr);
            } else {
                this->insert_from(prev, std::move(first), last);
            }
        }

        // Resizes to `n` elements, making new ones from `args`.
        template<typename... Args>
        constexpr void resize_with(size_type n, const Args&... args) {
            node_base* prev = &this->head;
            for (; n != 0 && prev->next != nullptr; --n) {
                prev = prev->next;
            }

            if (n == 0) {
                this->free_between(prev, nullptr);
            } else {
                this->insert_n(prev, n, args...);
            }
        }

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr forward_list() noexcept(noexcept(allocator_type()))
            : forward_list(allocator_type()) {}

        constexpr explicit forward_list(const allocator_type& alloc) noexcept
            : alloc(alloc) {}

        // `n` value-initialized elements.
        constexpr explicit forward_list(
            const size_type n,
            const allocator_type& alloc = allocator_type()
        ) : forward_list(alloc) {
            this->append_n(&this->head, n);
        }

        // `n` copies of `value`.
        constexpr forward_list(
            const size_type n,
            const value_type& value,
            const allocator_type& alloc = allocator_type()
        ) : forward_list(alloc) {
            this->append_n(&this->head, n, value);
        }

        template<std::input_iterator InputIt>
        constexpr forward_list(
            InputIt first,
            InputIt last,
            const allocator_type& alloc = allocator_type()
        ) : forward_list(alloc) {
            this->append_from(&this->head, std::move(first), std::move(last));
        }

        template<detail::forward_list::container_compatible_range<T> R>
        constexpr forward_list(
            std::from_range_t,
            R&& range,
            const allocator_type& alloc = allocator_type()
        ) : forward_list(alloc) {
            this->append_from(
                &this->head,
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        constexpr forward_list(
            const std::initializer_list<value_type> values,
            const allocator_type& alloc = allocator_type()
        ) : forward_list(alloc) {
            this->append_from(&this->head, values.begin(), values.end());
        }

        constexpr forward_list(const forward_list& other)
            : forward_list(
                other,
                alloc_traits::select_on_container_copy_construction(
                    other.alloc
                )
            ) {}

        constexpr forward_list(
            const forward_list& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : forward_list(alloc) {
            this->append_from(&this->head, other.begin(), other.end());
        }

        constexpr forward_list(forward_list&& other) noexcept
            : alloc(std::move(other.alloc)), head(std::move(other.head)) {}

        // Takes `other`'s nodes if `alloc` can free them, and otherwise moves
        // its elements one by one, leaving them moved-from in `other`.
        constexpr forward_list(
            forward_list&& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : forward_list(alloc) {
            if (
                alloc_traits::is_always_equal::value ||
                this->alloc == other.alloc
            ) {
                this->head = std::move(other.head);
            } else {
                this->append_from(
                    &this->head,
                    std::make_move_iterator(other.begin()),
                    std::make_move_iterator(other.end())
                );
            }
        }

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~forward_list() { this->clear(); }

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(const forward_list& other) -> forward_list& {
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

        constexpr auto operator=(forward_list&& other) noexcept(
            alloc_traits::propagate_on_container_move_assignment::value ||
            alloc_traits::is_always_equal::value
        ) -> forward_list& {
            if (this == std::addressof(other)) {
                return *this;
            }

            if constexpr (
                alloc_traits::propagate_on_container_move_assignment::value
            ) {
                this->clear();
                this->alloc = std::move(other.alloc);
                this->head = std::move(other.head);
            } else if constexpr (alloc_traits::is_always_equal::value) {
                this->clear();
                this->head = std::move(other.head);
            } else if (this->alloc == other.alloc) {
                this->clear();
                this->head = std::move(other.head);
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
        ) -> forward_list& {
            this->assign_from(values.begin(), values.end());
            return *this;
        }

        // ── Methods ─────────────────────────────────────────────────────────
        constexpr void assign(size_type n, const value_type& value) {
            node_base* prev = &this->head;
            for (; n != 0 && prev->next != nullptr; --n) {
                value_of(prev->next) = value;
                prev = prev->next;
            }

            // `value` may be an element, so make the new ones before freeing
            // any old ones.
            if (n != 0) {
                this->insert_n(prev, n, value);
            } else {
                this->free_between(prev, nullptr);
            }
        }

        template<std::input_iterator InputIt>
        constexpr void assign(InputIt first, InputIt last) {
            this->assign_from(std::move(first), std::move(last));
        }

        constexpr void assign(const std::initializer_list<value_type> values) {
            this->assign_from(values.begin(), values.end());
        }

        template<detail::forward_list::container_compatible_range<T> R>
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
            return iterator(&this->head);
        }

        [[nodiscard]]
        constexpr auto before_begin() const noexcept -> const_iterator {
            // A `const_iterator` never writes through its pointer; only a
            // non-const list does.
            return const_iterator(const_cast<node_base*>(&this->head));
        }

        [[nodiscard]]
        constexpr auto cbefore_begin() const noexcept -> const_iterator {
            return this->before_begin();
        }

        [[nodiscard]]
        constexpr auto begin() noexcept -> iterator {
            return iterator(this->head.next);
        }

        [[nodiscard]]
        constexpr auto begin() const noexcept -> const_iterator {
            return const_iterator(this->head.next);
        }

        [[nodiscard]]
        constexpr auto cbegin() const noexcept -> const_iterator {
            return this->begin();
        }

        [[nodiscard]]
        constexpr auto end() noexcept -> iterator { return iterator(); }

        [[nodiscard]]
        constexpr auto end() const noexcept -> const_iterator {
            return const_iterator();
        }

        [[nodiscard]]
        constexpr auto cend() const noexcept -> const_iterator {
            return const_iterator();
        }

        [[nodiscard]]
        constexpr auto empty() const noexcept -> bool {
            return !this->head.has_next();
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
        template<detail::forward_list::container_compatible_range<T> R>
        constexpr void prepend_range(R&& range) {
            this->insert_from(
                &this->head,
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        // Only a non-empty list has a first element to remove.
        constexpr void pop_front() noexcept {
            this->erase_after(this->cbefore_begin());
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
            made->next = position.node_->next;
            position.node_->next = made;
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

        template<detail::forward_list::container_compatible_range<T> R>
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
            node_base* const last = position.node_->next->next;
            this->free_between(position.node_, last);
            return iterator(last);
        }

        // Removes the elements between `position` and `last`, but neither of
        // those two, and returns `last`.
        constexpr auto erase_after(
            const const_iterator position,
            const const_iterator last
        ) noexcept -> iterator {
            // An empty range may have `position == last`.
            if (position != last) {
                this->free_between(position.node_, last.node_);
            }
            return iterator(last.node_);
        }

        constexpr void swap(forward_list& other) noexcept(
            alloc_traits::propagate_on_container_swap::value ||
            alloc_traits::is_always_equal::value
        ) {
            using std::swap;
            if constexpr (alloc_traits::propagate_on_container_swap::value) {
                swap(this->alloc, other.alloc);
            }
            swap(this->head.next, other.head.next);
        }

        // Grows with value-initialized elements, or shrinks from the end. If
        // growing throws, the list is unchanged.
        constexpr void resize(const size_type n) { this->resize_with(n); }

        constexpr void resize(const size_type n, const value_type& value) {
            this->resize_with(n, value);
        }

        constexpr void clear() noexcept {
            this->free_between(&this->head, nullptr);
        }

        // Splicing moves nodes from `other` without copying or moving their
        // elements, so the two lists' allocators must be equal.
        constexpr void splice_after(
            const const_iterator position,
            forward_list& other
        ) noexcept {
            this->splice_after(
                position,
                other,
                other.cbefore_begin(),
                other.cend()
            );
        }

        constexpr void splice_after(
            const const_iterator position,
            forward_list&& other
        ) noexcept {
            this->splice_after(position, other);
        }

        // Moves only the element after `it`.
        constexpr void splice_after(
            const const_iterator position,
            forward_list&,
            const const_iterator it
        ) noexcept {
            if (position == it || position.node_ == it.node_->next) {
                return;
            }
            relink_after(position.node_, it.node_);
        }

        constexpr void splice_after(
            const const_iterator position,
            forward_list&& other,
            const const_iterator it
        ) noexcept {
            this->splice_after(position, other, it);
        }

        // Moves the elements between `first` and `last`, but neither of those
        // two. `position` must not be one of the elements moved.
        constexpr void splice_after(
            const const_iterator position,
            forward_list&,
            const const_iterator first,
            const const_iterator last
        ) noexcept {
            if (first == last || first.node_->next == last.node_) {
                return;
            }

            node_base* tail = first.node_->next;
            while (tail->next != last.node_) {
                tail = tail->next;
            }

            // Unlink before linking, as `position` may be `first` or `last`.
            node_base* const moved = std::exchange(
                first.node_->next,
                last.node_
            );
            tail->next = std::exchange(position.node_->next, moved);
        }

        constexpr void splice_after(
            const const_iterator position,
            forward_list&& other,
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
            forward_list removed(this->alloc);
            size_type count = 0;
            node_base* prev = &this->head;
            while (prev->next != nullptr) {
                if (pred(value_of(prev->next))) {
                    relink_after(&removed.head, prev);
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

            forward_list removed(this->alloc);
            size_type count = 0;
            node_base* prev = this->head.next;
            while (prev->next != nullptr) {
                if (pred(value_of(prev->next), value_of(prev))) {
                    relink_after(&removed.head, prev);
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
        constexpr void merge(forward_list& other) {
            this->merge(other, std::less<>());
        }

        constexpr void merge(forward_list&& other) {
            this->merge(other, std::less<>());
        }

        template<typename Compare>
        constexpr void merge(forward_list& other, Compare comp) {
            if (this == std::addressof(other)) {
                return;
            }

            node_base* prev = &this->head;
            while (prev->next != nullptr && !other.empty()) {
                if (comp(value_of(other.head.next), value_of(prev->next))) {
                    relink_after(prev, &other.head);
                }
                prev = prev->next;
            }

            if (!other.empty()) {
                prev->next = std::exchange(other.head.next, nullptr);
            }
        }

        template<typename Compare>
        constexpr void merge(forward_list&& other, Compare comp) {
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
                node_base* prev = &this->head;
                while (prev->next != nullptr) {
                    node_base* mid = prev;
                    for (
                        size_type i = 0;
                        i < width && mid->next != nullptr;
                        ++i
                    ) {
                        mid = mid->next;
                    }

                    if (mid->next == nullptr) {
                        break;
                    }
                    prev = merge_runs(prev, mid, width, comp);
                    merged = true;
                }
            }
        }

        constexpr void reverse() noexcept {
            node_base* current = std::exchange(this->head.next, nullptr);
            while (current != nullptr) {
                node_base* const next = current->next;
                current->next = this->head.next;
                this->head.next = current;
                current = next;
            }
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    template<
        std::input_iterator InputIt,
        detail::forward_list::allocator_like Alloc =
            std::allocator<std::iter_value_t<InputIt>>
    >
    forward_list(InputIt, InputIt, Alloc = Alloc())
        -> forward_list<std::iter_value_t<InputIt>, Alloc>;

    template<
        std::ranges::input_range R,
        detail::forward_list::allocator_like Alloc =
            std::allocator<std::ranges::range_value_t<R>>
    >
    forward_list(std::from_range_t, R&&, Alloc = Alloc())
        -> forward_list<std::ranges::range_value_t<R>, Alloc>;

    // ── Operators ───────────────────────────────────────────────────────────
    template<typename T, typename Allocator>
    requires std::equality_comparable<T>
    [[nodiscard]]
    constexpr auto operator==(
        const forward_list<T, Allocator>& lhs,
        const forward_list<T, Allocator>& rhs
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
        const forward_list<T, Allocator>& lhs,
        const forward_list<T, Allocator>& rhs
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
        forward_list<T, Allocator>& lhs,
        forward_list<T, Allocator>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }

    // Removes every element equal to `value`, and returns how many.
    template<typename T, typename Allocator, typename U = T>
    constexpr auto erase(
        forward_list<T, Allocator>& list,
        const U& value
    ) -> typename forward_list<T, Allocator>::size_type {
        return list.remove_if([&](const auto& element) -> bool {
            return element == value;
        });
    }

    // Removes every element for which `pred` is true, and returns how many.
    template<typename T, typename Allocator, typename Predicate>
    constexpr auto erase_if(
        forward_list<T, Allocator>& list,
        Predicate pred
    ) -> typename forward_list<T, Allocator>::size_type {
        return list.remove_if(std::move(pred));
    }
} // namespace containers

namespace containers::pmr {
    // ── Type Aliases ────────────────────────────────────────────────────────
    template<typename T>
    using forward_list =
        containers::forward_list<T, std::pmr::polymorphic_allocator<T>>;
} // namespace containers::pmr

#endif // #ifndef CONTAINERS_FORWARD_LIST_HPP
