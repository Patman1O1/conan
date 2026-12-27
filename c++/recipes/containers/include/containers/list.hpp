#ifndef CONTAINERS_LIST_HPP
#define CONTAINERS_LIST_HPP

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
#include "containers/detail/list/concepts.hpp"
#include "containers/detail/list/const_iterator.hpp"
#include "containers/detail/list/iterator.hpp"
#include "containers/detail/list/node.hpp"
#include "containers/detail/list/node_base.hpp"
#include "containers/detail/synth_three_way_fn.hpp"

namespace containers {
    // ── `class list` Definition ─────────────────────────────────────────────
    // A doubly linked list, interchangeable with `std::list<T, Allocator>`.
    //
    // New elements are built in a separate list and linked in only once they
    // are all made, so if making one throws, the list is unchanged, and
    // arguments that refer into the list (`list.push_back(list.front())`)
    // stay valid.
    template<typename T, typename Allocator = std::allocator<T>>
    class list {
        static_assert(
            std::is_same_v<typename Allocator::value_type, T>,
            "containers::list: Allocator::value_type must be T"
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

        using iterator = detail::list::iterator<T, Allocator>;

        using const_iterator =
            detail::list::const_iterator<T, Allocator>;

        using reverse_iterator = std::reverse_iterator<iterator>;

        using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using alloc_traits = std::allocator_traits<allocator_type>;

        using node_base = detail::list::node_base;

        using node_type = detail::list::node<value_type>;

        using node_allocator_type =
            alloc_traits::template rebind_alloc<node_type>;

        using node_alloc_traits = std::allocator_traits<node_allocator_type>;

        using node_pointer = node_alloc_traits::pointer;

        // ── Fields ──────────────────────────────────────────────────────────
        [[no_unique_address]]
        allocator_type alloc;

        // Comes after the last element, and holds no value. It is the only
        // node with no next one, which is how iterators recognize the end.
        node_base tail;

        // The first element's node, or `tail` if there are no elements.
        node_base* head;

        size_type count;

        // ── Static Methods (Private) ────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto value_of(
            node_base* const node
        ) noexcept -> reference {
            return static_cast<node_type*>(node)->value;
        }

        // ── Methods (Private) ───────────────────────────────────────────────
        // Makes `left` and `right` neighbours. A null `left` stands for the
        // start of the list.
        constexpr void join(
            node_base* const left,
            node_base* const right
        ) noexcept {
            right->prev = left;
            if (left != nullptr) {
                left->next = right;
            } else {
                this->head = right;
            }
        }

        // Moves the `n` nodes from `first` to `last`, both included, out of
        // `other` and to just before `where`, which must not be one of them.
        constexpr void relink(
            node_base* const where,
            list& other,
            node_base* const first,
            node_base* const last,
            const size_type n
        ) noexcept {
            other.join(first->prev, last->next);
            other.count -= n;

            this->join(where->prev, first);
            this->join(last, where);
            this->count += n;
        }

        // Exchanges all nodes with `other`, but not the allocators. The two
        // `tail`s stay where they are, so the last nodes are linked to their
        // new one.
        constexpr void swap_nodes(list& other) noexcept {
            using std::swap;
            swap(this->head, other.head);
            swap(this->tail.prev, other.tail.prev);
            swap(this->count, other.count);
            this->join(this->tail.prev, &this->tail);
            other.join(other.tail.prev, &other.tail);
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
            while (left != right && n != 0 && right != &this->tail) {
                if (comp(value_of(right), value_of(left))) {
                    node_base* const moved = right;
                    right = right->next;
                    --n;
                    this->relink(left, *this, moved, moved, 1);
                } else {
                    left = left->next;
                }
            }

            for (; n != 0 && right != &this->tail; --n) {
                right = right->next;
            }
            return right;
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
                detail::list::deferred_value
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

        // Unlinks and frees the nodes from `first` up to `last`.
        constexpr void free_range(
            node_base* first,
            node_base* const last
        ) noexcept {
            this->join(first->prev, last);
            while (first != last) {
                this->free_node(std::exchange(first, first->next));
                --this->count;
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

        // Inserts the elements of `[first, last)` before `position`. Returns
        // the first one, or `position` if there are none.
        template<typename It, typename Sent>
        constexpr auto insert_from(
            const const_iterator position,
            It first,
            const Sent last
        ) -> iterator {
            list added(this->alloc);
            added.append_from(std::move(first), last);
            return this->take(position, added);
        }

        // Inserts `n` elements, each made from `args`, before `position`.
        // Returns the first one, or `position` if there are none.
        template<typename... Args>
        constexpr auto insert_n(
            const const_iterator position,
            const size_type n,
            const Args&... args
        ) -> iterator {
            list added(this->alloc);
            added.append_n(n, args...);
            return this->take(position, added);
        }

        // Moves all of `other` to before `position`. Returns the first
        // element moved, or `position` if there are none.
        constexpr auto take(
            const const_iterator position,
            list& other
        ) noexcept -> iterator {
            if (other.empty()) {
                return iterator(position.node_);
            }

            node_base* const first = other.head;
            this->relink(
                position.node_,
                other,
                first,
                other.tail.prev,
                other.count
            );
            return iterator(first);
        }

        // Replaces the elements with those of `[first, last)`, reusing the
        // nodes already here.
        template<typename It, typename Sent>
        constexpr void assign_from(It first, const Sent last) {
            node_base* node = this->head;
            for (; node != &this->tail && first != last; ++first) {
                value_of(node) = *first;
                node = node->next;
            }

            if (node != &this->tail) {
                this->free_range(node, &this->tail);
            } else {
                this->insert_from(this->cend(), std::move(first), last);
            }
        }

        // Resizes to `n` elements, making new ones from `args`.
        template<typename... Args>
        constexpr void resize_with(const size_type n, const Args&... args) {
            if (n > this->count) {
                this->insert_n(this->cend(), n - this->count, args...);
            }

            while (this->count > n) {
                this->pop_back();
            }
        }

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr list() noexcept(noexcept(allocator_type()))
            : list(allocator_type()) {}

        constexpr explicit list(const allocator_type& alloc) noexcept
            : alloc(alloc), head(&this->tail), count(0) {}

        // `n` value-initialized elements.
        constexpr explicit list(
            const size_type n,
            const allocator_type& alloc = allocator_type()
        ) : list(alloc) {
            this->append_n(n);
        }

        // `n` copies of `value`.
        constexpr list(
            const size_type n,
            const value_type& value,
            const allocator_type& alloc = allocator_type()
        ) : list(alloc) {
            this->append_n(n, value);
        }

        template<std::input_iterator InputIt>
        constexpr list(
            InputIt first,
            InputIt last,
            const allocator_type& alloc = allocator_type()
        ) : list(alloc) {
            this->append_from(std::move(first), std::move(last));
        }

        template<detail::list::container_compatible_range<T> R>
        constexpr list(
            std::from_range_t,
            R&& range,
            const allocator_type& alloc = allocator_type()
        ) : list(alloc) {
            this->append_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        constexpr list(
            const std::initializer_list<value_type> values,
            const allocator_type& alloc = allocator_type()
        ) : list(alloc) {
            this->append_from(values.begin(), values.end());
        }

        constexpr list(const list& other)
            : list(
                other,
                alloc_traits::select_on_container_copy_construction(
                    other.alloc
                )
            ) {}

        constexpr list(
            const list& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : list(alloc) {
            this->append_from(other.begin(), other.end());
        }

        constexpr list(list&& other) noexcept
            : alloc(std::move(other.alloc)), head(&this->tail), count(0) {
            this->swap_nodes(other);
        }

        // Takes `other`'s nodes if `alloc` can free them, and otherwise moves
        // its elements one by one, leaving them moved-from in `other`.
        constexpr list(
            list&& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : list(alloc) {
            if (
                alloc_traits::is_always_equal::value ||
                this->alloc == other.alloc
            ) {
                this->swap_nodes(other);
            } else {
                this->append_from(
                    std::make_move_iterator(other.begin()),
                    std::make_move_iterator(other.end())
                );
            }
        }

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~list() { this->clear(); }

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(const list& other) -> list& {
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

        constexpr auto operator=(list&& other) noexcept(
            alloc_traits::propagate_on_container_move_assignment::value ||
            alloc_traits::is_always_equal::value
        ) -> list& {
            if (this == std::addressof(other)) {
                return *this;
            }

            if constexpr (
                alloc_traits::propagate_on_container_move_assignment::value
            ) {
                this->clear();
                this->alloc = std::move(other.alloc);
                this->swap_nodes(other);
            } else if constexpr (alloc_traits::is_always_equal::value) {
                this->clear();
                this->swap_nodes(other);
            } else if (this->alloc == other.alloc) {
                this->clear();
                this->swap_nodes(other);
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
        ) -> list& {
            this->assign_from(values.begin(), values.end());
            return *this;
        }

        // ── Methods ─────────────────────────────────────────────────────────
        constexpr void assign(size_type n, const value_type& value) {
            node_base* node = this->head;
            for (; n != 0 && node != &this->tail; --n) {
                value_of(node) = value;
                node = node->next;
            }

            // `value` may be an element, so make the new ones before freeing
            // any old ones.
            if (n != 0) {
                this->insert_n(this->cend(), n, value);
            } else {
                this->free_range(node, &this->tail);
            }
        }

        template<std::input_iterator InputIt>
        constexpr void assign(InputIt first, InputIt last) {
            this->assign_from(std::move(first), std::move(last));
        }

        constexpr void assign(const std::initializer_list<value_type> values) {
            this->assign_from(values.begin(), values.end());
        }

        template<detail::list::container_compatible_range<T> R>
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

        [[nodiscard]]
        constexpr auto begin() noexcept -> iterator {
            return iterator(this->head);
        }

        [[nodiscard]]
        constexpr auto begin() const noexcept -> const_iterator {
            return const_iterator(this->head);
        }

        [[nodiscard]]
        constexpr auto cbegin() const noexcept -> const_iterator {
            return this->begin();
        }

        [[nodiscard]]
        constexpr auto end() noexcept -> iterator {
            return iterator(&this->tail);
        }

        [[nodiscard]]
        constexpr auto end() const noexcept -> const_iterator {
            // A `const_iterator` never writes through its pointer; only a
            // non-const list does.
            return const_iterator(const_cast<node_base*>(&this->tail));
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

        template<typename... Args>
        constexpr auto emplace_front(Args&&... args) -> reference {
            return *this->emplace(
                this->cbegin(),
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
        template<detail::list::container_compatible_range<T> R>
        constexpr void prepend_range(R&& range) {
            this->insert_range(this->cbegin(), std::forward<R>(range));
        }

        // Only a non-empty list has a first element to remove.
        constexpr void pop_front() noexcept {
            this->erase(this->cbegin());
        }

        template<typename... Args>
        constexpr auto emplace_back(Args&&... args) -> reference {
            return *this->emplace(
                this->cend(),
                std::forward<Args>(args)...
            );
        }

        constexpr void push_back(const value_type& value) {
            this->emplace_back(value);
        }

        constexpr void push_back(value_type&& value) {
            this->emplace_back(std::move(value));
        }

        template<detail::list::container_compatible_range<T> R>
        constexpr void append_range(R&& range) {
            this->insert_range(this->cend(), std::forward<R>(range));
        }

        // Only a non-empty list has a last element to remove.
        constexpr void pop_back() noexcept {
            this->erase(std::prev(this->cend()));
        }

        // Inserting happens just before `position`, and returns the first
        // element inserted, or `position` if there are none.
        template<typename... Args>
        constexpr auto emplace(
            const const_iterator position,
            Args&&... args
        ) -> iterator {
            node_base* const made = this->make_node(
                std::forward<Args>(args)...
            );
            this->join(position.node_->prev, made);
            this->join(made, position.node_);
            ++this->count;
            return iterator(made);
        }

        constexpr auto insert(
            const const_iterator position,
            const value_type& value
        ) -> iterator {
            return this->emplace(position, value);
        }

        constexpr auto insert(
            const const_iterator position,
            value_type&& value
        ) -> iterator {
            return this->emplace(position, std::move(value));
        }

        constexpr auto insert(
            const const_iterator position,
            const size_type n,
            const value_type& value
        ) -> iterator {
            return this->insert_n(position, n, value);
        }

        template<std::input_iterator InputIt>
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

        constexpr auto insert(
            const const_iterator position,
            const std::initializer_list<value_type> values
        ) -> iterator {
            return this->insert_from(position, values.begin(), values.end());
        }

        template<detail::list::container_compatible_range<T> R>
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
            this->free_range(first.node_, last.node_);
            return iterator(last.node_);
        }

        constexpr void swap(list& other) noexcept(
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
            this->free_range(this->head, &this->tail);
        }

        // Splicing moves nodes from `other` to before `position` without
        // copying or moving their elements, so the two lists' allocators must
        // be equal. This first one moves all of `other`, which must be a
        // different list.
        constexpr void splice(
            const const_iterator position,
            list& other
        ) noexcept {
            this->take(position, other);
        }

        constexpr void splice(
            const const_iterator position,
            list&& other
        ) noexcept {
            this->splice(position, other);
        }

        // Moves only the element at `it`.
        constexpr void splice(
            const const_iterator position,
            list& other,
            const const_iterator it
        ) noexcept {
            if (position == it || position == std::next(it)) {
                return;
            }
            this->relink(position.node_, other, it.node_, it.node_, 1);
        }

        constexpr void splice(
            const const_iterator position,
            list&& other,
            const const_iterator it
        ) noexcept {
            this->splice(position, other, it);
        }

        // Moves the elements of `[first, last)`. `position` must not be one
        // of them.
        constexpr void splice(
            const const_iterator position,
            list& other,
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
                last.node_->prev,
                n
            );
        }

        constexpr void splice(
            const const_iterator position,
            list&& other,
            const const_iterator first,
            const const_iterator last
        ) noexcept {
            this->splice(position, other, first, last);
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
            list removed(this->alloc);
            iterator it = this->begin();
            while (it != this->end()) {
                const iterator current = it++;
                if (pred(*current)) {
                    removed.splice(removed.cend(), *this, current);
                }
            }
            return removed.size();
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

            list removed(this->alloc);
            iterator it = std::next(this->begin());
            while (it != this->end()) {
                const iterator current = it++;
                if (pred(*current, *std::prev(current))) {
                    removed.splice(removed.cend(), *this, current);
                }
            }
            return removed.size();
        }

        // Moves the nodes of `other` into this list, keeping it sorted. Both
        // must already be sorted, and have equal allocators. Of equal
        // elements, this list's come first.
        constexpr void merge(list& other) {
            this->merge(other, std::less<>());
        }

        constexpr void merge(list&& other) {
            this->merge(other, std::less<>());
        }

        template<typename Compare>
        constexpr void merge(list& other, Compare comp) {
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
        constexpr void merge(list&& other, Compare comp) {
            this->merge(other, std::move(comp));
        }

        // Sorts without moving any element out of its node, and keeps equal
        // elements in order.
        constexpr void sort() { this->sort(std::less<>()); }

        template<typename Compare>
        constexpr void sort(Compare comp) {
            // Merge neighbouring runs of 1 node, then 2, then 4, until a
            // single run holds the whole list.
            for (size_type width = 1; width < this->count; width *= 2) {
                node_base* left = this->head;
                while (left != &this->tail) {
                    node_base* right = left;
                    for (
                        size_type i = 0;
                        i < width && right != &this->tail;
                        ++i
                    ) {
                        right = right->next;
                    }
                    left = this->merge_runs(left, right, width, comp);
                }
            }
        }

        constexpr void reverse() noexcept {
            // Take each node in turn and put it at the front.
            node_base* node = this->head;
            while (node != &this->tail) {
                node_base* const next = node->next;
                if (node != this->head) {
                    this->relink(this->head, *this, node, node, 1);
                }
                node = next;
            }
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    template<
        std::input_iterator InputIt,
        detail::list::allocator_like Alloc =
            std::allocator<std::iter_value_t<InputIt>>
    >
    list(InputIt, InputIt, Alloc = Alloc())
        -> list<std::iter_value_t<InputIt>, Alloc>;

    template<
        std::ranges::input_range R,
        detail::list::allocator_like Alloc =
            std::allocator<std::ranges::range_value_t<R>>
    >
    list(std::from_range_t, R&&, Alloc = Alloc())
        -> list<std::ranges::range_value_t<R>, Alloc>;

    // ── Operators ───────────────────────────────────────────────────────────
    template<typename T, typename Allocator>
    requires std::equality_comparable<T>
    [[nodiscard]]
    constexpr auto operator==(
        const list<T, Allocator>& lhs,
        const list<T, Allocator>& rhs
    ) -> bool {
        return lhs.size() == rhs.size() &&
            std::equal(lhs.begin(), lhs.end(), rhs.begin());
    }

    // Compares element by element. Elements are ordered with `<=>` when they
    // have it, and otherwise with `<`.
    template<typename T, typename Allocator>
    requires requires(const T& value) {
        { value < value } -> std::convertible_to<bool>;
    }
    [[nodiscard]]
    constexpr auto operator<=>(
        const list<T, Allocator>& lhs,
        const list<T, Allocator>& rhs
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
        list<T, Allocator>& lhs,
        list<T, Allocator>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }

    // Removes every element equal to `value`, and returns how many.
    template<typename T, typename Allocator, typename U = T>
    constexpr auto erase(
        list<T, Allocator>& container,
        const U& value
    ) -> typename list<T, Allocator>::size_type {
        return container.remove_if([&](const auto& element) -> bool {
            return element == value;
        });
    }

    // Removes every element for which `pred` is true, and returns how many.
    template<typename T, typename Allocator, typename Predicate>
    constexpr auto erase_if(
        list<T, Allocator>& container,
        Predicate pred
    ) -> typename list<T, Allocator>::size_type {
        return container.remove_if(std::move(pred));
    }
} // namespace containers

namespace containers::pmr {
    // ── Type Aliases ────────────────────────────────────────────────────────
    template<typename T>
    using list = containers::list<T, std::pmr::polymorphic_allocator<T>>;
} // namespace containers::pmr

#endif // #ifndef CONTAINERS_LIST_HPP
