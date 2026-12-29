#ifndef CONTAINERS_INTRUSIVE_LIST_HPP
#define CONTAINERS_INTRUSIVE_LIST_HPP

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
#include "containers/detail/intrusive_list/concepts.hpp"
#include "containers/detail/intrusive_list/const_iterator.hpp"
#include "containers/detail/intrusive_list/iterator.hpp"
#include "containers/detail/synth_three_way_fn.hpp"
#include "containers/intrusive_list_hook.hpp"

namespace containers {
    // ── `class intrusive_list` Definition ───────────────────────────────────
    // A doubly linked list of objects that live elsewhere, with the interface
    // of `std::list` as far as that makes sense for objects it doesn't own.
    // `T` must publicly inherit `intrusive_list_hook<Tag>`.
    //
    // The list never allocates, copies, moves or destroys an element. It only
    // links the objects it is given, so each must outlive its time in the
    // list, and must not be in another list with the same `Tag`. Removing an
    // element only unlinks it. The `*_and_dispose` methods then also pass a
    // pointer to it to `disposer`, which may destroy it but must not throw.
    template<typename T, typename Tag = void>
    class intrusive_list {
        static_assert(
            std::is_same_v<T, std::remove_cvref_t<T>>,
            "containers::intrusive_list: T must not be const, volatile or a "
            "reference"
        );

    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        using tag_type = Tag;

        using hook_type = intrusive_list_hook<Tag>;

        using size_type = std::size_t;

        using difference_type = std::ptrdiff_t;

        using reference = value_type&;

        using const_reference = const value_type&;

        using pointer = value_type*;

        using const_pointer = const value_type*;

        using iterator = detail::intrusive_list::iterator<T, Tag>;

        using const_iterator =
            detail::intrusive_list::const_iterator<T, Tag>;

        using reverse_iterator = std::reverse_iterator<iterator>;

        using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    private:
        // ── Fields ──────────────────────────────────────────────────────────
        // Comes after the last element, and belongs to no object. It is the
        // only hook with no next one, which is how iterators recognize the
        // end.
        hook_type tail;

        // The first element's hook, or `tail` if there are no elements.
        hook_type* head;

        size_type count;

        // ── Static Methods (Private) ────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto value_of(
            hook_type* const hook
        ) noexcept -> reference {
            return static_cast<reference>(*hook);
        }

        [[nodiscard]]
        static constexpr auto hook_of(
            reference value
        ) noexcept -> hook_type* {
            // Checked here and not in the class, so that `T` can have a list
            // of itself as a member.
            static_assert(
                std::derived_from<T, hook_type>,
                "containers::intrusive_list: T must publicly inherit "
                "intrusive_list_hook<Tag>"
            );
            return std::addressof(static_cast<hook_type&>(value));
        }

        // ── Methods (Private) ───────────────────────────────────────────────
        // Makes `left` and `right` neighbours. A null `left` stands for the
        // start of the list.
        constexpr void join(
            hook_type* const left,
            hook_type* const right
        ) noexcept {
            right->links_.prev = left;
            if (left != nullptr) {
                left->links_.next = right;
            } else {
                this->head = right;
            }
        }

        // Moves the `n` elements from `first` to `last`, both included, out
        // of `other` and to just before `where`, which must not be one of
        // them.
        constexpr void relink(
            hook_type* const where,
            intrusive_list& other,
            hook_type* const first,
            hook_type* const last,
            const size_type n
        ) noexcept {
            other.join(first->links_.prev, last->links_.next);
            other.count -= n;

            this->join(where->links_.prev, first);
            this->join(last, where);
            this->count += n;
        }

        // Exchanges all elements with `other`. The two `tail`s stay where
        // they are, so the last elements are linked to their new one.
        constexpr void swap_hooks(intrusive_list& other) noexcept {
            using std::swap;
            swap(this->head, other.head);
            swap(this->tail.links_.prev, other.tail.links_.prev);
            swap(this->count, other.count);
            this->join(this->tail.links_.prev, &this->tail);
            other.join(other.tail.links_.prev, &other.tail);
        }

        // Merges two neighbouring sorted runs: the one from `left` up to
        // `right`, and the one of at most `n` elements from `right`. Returns
        // the hook after them. Every element stays linked throughout, so none
        // is lost if `comp` throws.
        template<typename Compare>
        constexpr auto merge_runs(
            hook_type* left,
            hook_type* right,
            size_type n,
            Compare& comp
        ) -> hook_type* {
            while (left != right && n != 0 && right != &this->tail) {
                if (comp(value_of(right), value_of(left))) {
                    hook_type* const moved = right;
                    right = right->links_.next;
                    --n;
                    this->relink(left, *this, moved, moved, 1);
                } else {
                    left = left->links_.next;
                }
            }

            for (; n != 0 && right != &this->tail; --n) {
                right = right->links_.next;
            }
            return right;
        }

        // Unlinks the elements from `first` up to `last`, and passes each to
        // `disposer` once the list no longer refers to it.
        template<typename Disposer>
        constexpr void unlink_range(
            hook_type* first,
            hook_type* const last,
            Disposer& disposer
        ) {
            while (first != last) {
                hook_type* const unlinked = first;
                first = first->links_.next;

                this->join(unlinked->links_.prev, first);
                unlinked->links_ = {};
                --this->count;
                disposer(std::addressof(value_of(unlinked)));
            }
        }

        // Adds the elements of `[first, last)` at the end, one by one.
        template<typename It, typename Sent>
        constexpr void append_from(It first, const Sent last) {
            for (; first != last; ++first) {
                this->push_back(*first);
            }
        }

        // Inserts the elements of `[first, last)` before `position`. Returns
        // the first one, or `position` if there are none. They are linked
        // into a separate list first, so if an iterator throws, this list is
        // unchanged and they are all unlinked again.
        template<typename It, typename Sent>
        constexpr auto insert_from(
            const const_iterator position,
            It first,
            const Sent last
        ) -> iterator {
            intrusive_list added;
            added.append_from(std::move(first), last);
            return this->take(position, added);
        }

        // Moves all of `other` to before `position`. Returns the first
        // element moved, or `position` if there are none.
        constexpr auto take(
            const const_iterator position,
            intrusive_list& other
        ) noexcept -> iterator {
            if (other.empty()) {
                return iterator(position.hook_);
            }

            hook_type* const first = other.head;
            this->relink(
                position.hook_,
                other,
                first,
                other.tail.links_.prev,
                other.count
            );
            return iterator(first);
        }

        // Removes every element whose iterator `pred` is true for, and
        // returns how many. `pred` may refer to an element, so they are only
        // disposed of at the end, or when `pred` throws.
        template<typename Predicate, typename Disposer>
        constexpr auto remove_where(
            iterator it,
            Predicate pred,
            Disposer& disposer
        ) -> size_type {
            intrusive_list removed;
            try {
                while (it != this->end()) {
                    const iterator current = it++;
                    if (pred(current)) {
                        removed.splice(removed.cend(), *this, current);
                    }
                }
            } catch (...) {
                removed.unlink_range(removed.head, &removed.tail, disposer);
                throw;
            }

            const size_type n = removed.count;
            removed.unlink_range(removed.head, &removed.tail, disposer);
            return n;
        }

        // ── Constants (Private) ─────────────────────────────────────────────
        // The disposer of the methods that only unlink.
        static constexpr auto keep = [](const pointer) noexcept -> void {};

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr intrusive_list() noexcept : head(&this->tail), count(0) {}

        // Links the objects that `[first, last)` refers to.
        template<detail::intrusive_list::element_iterator<T> InputIt>
        constexpr intrusive_list(InputIt first, InputIt last)
            : intrusive_list() {
            this->append_from(std::move(first), std::move(last));
        }

        template<detail::intrusive_list::element_range<T> R>
        constexpr intrusive_list(std::from_range_t, R&& range)
            : intrusive_list() {
            this->append_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        // An object can't be in two lists with the same tag.
        intrusive_list(const intrusive_list&) = delete;

        constexpr intrusive_list(intrusive_list&& other) noexcept
            : intrusive_list() {
            this->swap_hooks(other);
        }

        // ── Destructor ──────────────────────────────────────────────────────
        // Unlinks every element.
        constexpr ~intrusive_list() { this->clear(); }

        // ── Operators ───────────────────────────────────────────────────────
        auto operator=(const intrusive_list&) -> intrusive_list& = delete;

        // Unlinks the elements already here.
        constexpr auto operator=(
            intrusive_list&& other
        ) noexcept -> intrusive_list& {
            if (this == std::addressof(other)) {
                return *this;
            }

            this->clear();
            this->swap_hooks(other);
            return *this;
        }

        // ── Static Methods ──────────────────────────────────────────────────
        // The iterator to `value`, which must be in a list. Takes constant
        // time.
        [[nodiscard]]
        static constexpr auto iterator_to(
            reference value
        ) noexcept -> iterator {
            return iterator(hook_of(value));
        }

        [[nodiscard]]
        static constexpr auto iterator_to(
            const_reference value
        ) noexcept -> const_iterator {
            // A `const_iterator` never writes through its pointer; only a
            // non-const list does.
            return const_iterator(hook_of(const_cast<reference>(value)));
        }

        // ── Methods ─────────────────────────────────────────────────────────
        // Unlinks the elements already here before linking the new ones.
        template<detail::intrusive_list::element_iterator<T> InputIt>
        constexpr void assign(InputIt first, InputIt last) {
            this->clear();
            this->append_from(std::move(first), std::move(last));
        }

        template<detail::intrusive_list::element_range<T> R>
        constexpr void assign_range(R&& range) {
            this->clear();
            this->append_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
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
            // As in `iterator_to`, nothing writes through this pointer.
            return const_iterator(const_cast<hook_type*>(&this->tail));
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

        // The most elements that iterator differences can count and that fit
        // in memory.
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

        constexpr void push_front(reference value) noexcept {
            this->insert(this->cbegin(), value);
        }

        // Inserts the elements at the front, in the order they have in
        // `range`.
        template<detail::intrusive_list::element_range<T> R>
        constexpr void prepend_range(R&& range) {
            this->insert_range(this->cbegin(), std::forward<R>(range));
        }

        // Only a non-empty list has a first element to remove.
        constexpr void pop_front() noexcept {
            this->erase(this->cbegin());
        }

        template<std::invocable<pointer> Disposer>
        constexpr void pop_front_and_dispose(Disposer disposer) {
            this->erase_and_dispose(this->cbegin(), std::move(disposer));
        }

        constexpr void push_back(reference value) noexcept {
            this->insert(this->cend(), value);
        }

        template<detail::intrusive_list::element_range<T> R>
        constexpr void append_range(R&& range) {
            this->insert_range(this->cend(), std::forward<R>(range));
        }

        // Only a non-empty list has a last element to remove.
        constexpr void pop_back() noexcept {
            this->erase(std::prev(this->cend()));
        }

        template<std::invocable<pointer> Disposer>
        constexpr void pop_back_and_dispose(Disposer disposer) {
            this->erase_and_dispose(
                std::prev(this->cend()),
                std::move(disposer)
            );
        }

        // Inserting happens just before `position`, and returns the first
        // element inserted, or `position` if there are none. The objects must
        // not be in a list with this `Tag` yet, not even this one.
        constexpr auto insert(
            const const_iterator position,
            reference value
        ) noexcept -> iterator {
            hook_type* const added = hook_of(value);
            this->join(position.hook_->links_.prev, added);
            this->join(added, position.hook_);
            ++this->count;
            return iterator(added);
        }

        template<detail::intrusive_list::element_iterator<T> InputIt>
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

        template<detail::intrusive_list::element_range<T> R>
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
            this->unlink_range(first.hook_, last.hook_, disposer);
            return iterator(last.hook_);
        }

        constexpr void swap(intrusive_list& other) noexcept {
            this->swap_hooks(other);
        }

        // Takes linear time, as it must unlink every element.
        constexpr void clear() noexcept { this->clear_and_dispose(keep); }

        template<std::invocable<pointer> Disposer>
        constexpr void clear_and_dispose(Disposer disposer) {
            this->unlink_range(this->head, &this->tail, disposer);
        }

        // Splicing moves elements from `other` to before `position`. This
        // first one moves all of `other`, which must be a different list.
        constexpr void splice(
            const const_iterator position,
            intrusive_list& other
        ) noexcept {
            this->take(position, other);
        }

        constexpr void splice(
            const const_iterator position,
            intrusive_list&& other
        ) noexcept {
            this->splice(position, other);
        }

        // Moves only the element at `it`.
        constexpr void splice(
            const const_iterator position,
            intrusive_list& other,
            const const_iterator it
        ) noexcept {
            if (position == it || position == std::next(it)) {
                return;
            }
            this->relink(position.hook_, other, it.hook_, it.hook_, 1);
        }

        constexpr void splice(
            const const_iterator position,
            intrusive_list&& other,
            const const_iterator it
        ) noexcept {
            this->splice(position, other, it);
        }

        // Moves the elements of `[first, last)`. `position` must not be one
        // of them.
        constexpr void splice(
            const const_iterator position,
            intrusive_list& other,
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
                position.hook_,
                other,
                first.hook_,
                last.hook_->links_.prev,
                n
            );
        }

        constexpr void splice(
            const const_iterator position,
            intrusive_list&& other,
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

        template<typename Predicate, std::invocable<pointer> Disposer>
        constexpr auto remove_and_dispose_if(
            Predicate pred,
            Disposer disposer
        ) -> size_type {
            return this->remove_where(
                this->begin(),
                [&](const iterator it) -> bool { return pred(*it); },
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

            return this->remove_where(
                std::next(this->begin()),
                [&](const iterator it) -> bool {
                    return pred(*it, *std::prev(it));
                },
                disposer
            );
        }

        // Moves the elements of `other` into this list, keeping it sorted.
        // Both must already be sorted. Of equal elements, this list's come
        // first.
        constexpr void merge(intrusive_list& other) {
            this->merge(other, std::less<>());
        }

        constexpr void merge(intrusive_list&& other) {
            this->merge(other, std::less<>());
        }

        template<typename Compare>
        constexpr void merge(intrusive_list& other, Compare comp) {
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
        constexpr void merge(intrusive_list&& other, Compare comp) {
            this->merge(other, std::move(comp));
        }

        // Sorts by relinking the elements, and keeps equal ones in order.
        constexpr void sort() { this->sort(std::less<>()); }

        template<typename Compare>
        constexpr void sort(Compare comp) {
            // Merge neighbouring runs of 1 element, then 2, then 4, until a
            // single run holds the whole list.
            for (size_type width = 1; width < this->count; width *= 2) {
                hook_type* left = this->head;
                while (left != &this->tail) {
                    hook_type* right = left;
                    for (
                        size_type i = 0;
                        i < width && right != &this->tail;
                        ++i
                    ) {
                        right = right->links_.next;
                    }
                    left = this->merge_runs(left, right, width, comp);
                }
            }
        }

        constexpr void reverse() noexcept {
            // Take each element in turn and put it at the front.
            hook_type* hook = this->head;
            while (hook != &this->tail) {
                hook_type* const next = hook->links_.next;
                if (hook != this->head) {
                    this->relink(this->head, *this, hook, hook, 1);
                }
                hook = next;
            }
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    template<std::input_iterator InputIt>
    intrusive_list(InputIt, InputIt)
        -> intrusive_list<std::iter_value_t<InputIt>>;

    template<std::ranges::input_range R>
    intrusive_list(std::from_range_t, R&&)
        -> intrusive_list<std::ranges::range_value_t<R>>;

    // ── Operators ───────────────────────────────────────────────────────────
    template<typename T, typename Tag>
    requires std::equality_comparable<T>
    [[nodiscard]]
    constexpr auto operator==(
        const intrusive_list<T, Tag>& lhs,
        const intrusive_list<T, Tag>& rhs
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
        const intrusive_list<T, Tag>& lhs,
        const intrusive_list<T, Tag>& rhs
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
        intrusive_list<T, Tag>& lhs,
        intrusive_list<T, Tag>& rhs
    ) noexcept {
        lhs.swap(rhs);
    }

    // Removes every element equal to `value`, and returns how many.
    template<typename T, typename Tag, typename U = T>
    constexpr auto erase(
        intrusive_list<T, Tag>& container,
        const U& value
    ) -> typename intrusive_list<T, Tag>::size_type {
        return container.remove_if([&](const auto& element) -> bool {
            return element == value;
        });
    }

    // Removes every element for which `pred` is true, and returns how many.
    template<typename T, typename Tag, typename Predicate>
    constexpr auto erase_if(
        intrusive_list<T, Tag>& container,
        Predicate pred
    ) -> typename intrusive_list<T, Tag>::size_type {
        return container.remove_if(std::move(pred));
    }
} // namespace containers

#endif // #ifndef CONTAINERS_INTRUSIVE_LIST_HPP
