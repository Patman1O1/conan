#ifndef CONTAINERS_INTRUSIVE_FORWARD_LIST_HPP
#define CONTAINERS_INTRUSIVE_FORWARD_LIST_HPP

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
#include "containers/detail/intrusive_forward_list/concepts.hpp"
#include "containers/detail/intrusive_forward_list/const_iterator.hpp"
#include "containers/detail/intrusive_forward_list/iterator.hpp"
#include "containers/detail/intrusive_forward_list/node_access.hpp"
#include "containers/detail/synth_three_way_fn.hpp"
#include "containers/intrusive_forward_list_hook.hpp"

namespace containers {
    // ── `class intrusive_forward_list` Definition ───────────────────────────
    // A singly linked list of objects that live elsewhere. It has the
    // interface of `std::forward_list`, except for what would need the list
    // to make, copy or own elements.
    //
    // `T` must publicly inherit `intrusive_forward_list_hook<Tag>`, which
    // holds the link, so the list never allocates. An element must not be
    // destroyed while it is in a list, and must not be inserted while it is
    // in another list with the same `Tag`. Removing an element, or destroying
    // the list, only unlinks.
    //
    // The `*_and_dispose` methods also pass a pointer to each element removed
    // to `disposer`, once it is unlinked. So elements made with `new` can be
    // freed with `std::default_delete<T>()`. A disposer must not throw.
    template<typename T, typename Tag = void>
    class intrusive_forward_list {
        static_assert(
            std::is_same_v<T, std::remove_cv_t<T>>,
            "containers::intrusive_forward_list: T must not be const or "
            "volatile"
        );

    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        using tag_type = Tag;

        using hook_type = intrusive_forward_list_hook<tag_type>;

        using size_type = std::size_t;

        using difference_type = std::ptrdiff_t;

        using reference = value_type&;

        using const_reference = const value_type&;

        using pointer = value_type*;

        using const_pointer = const value_type*;

        using iterator = detail::intrusive_forward_list::iterator<T, Tag>;

        using const_iterator =
            detail::intrusive_forward_list::const_iterator<T, Tag>;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using access =
            detail::intrusive_forward_list::node_access<value_type, tag_type>;

        // ── `struct keep` Definition ────────────────────────────────────────
        // The disposer of the methods that only unlink.
        struct keep {
            // ── Operators ───────────────────────────────────────────────────
            constexpr void operator()(const_pointer) const noexcept {}
        };

        // ── `struct removed_elements` Definition ────────────────────────────
        // Holds elements until it is destroyed, and then disposes of them in
        // the order they were added. They are kept that long because a
        // predicate may refer to one of them, and are disposed of even if the
        // predicate throws.
        template<typename Disposer>
        struct removed_elements {
            // ── Fields ──────────────────────────────────────────────────────
            intrusive_forward_list list;

            hook_type* tail;

            Disposer& disposer;

            size_type count = 0;

            // ── Constructors ────────────────────────────────────────────────
            explicit constexpr removed_elements(
                Disposer& disposer
            ) noexcept : tail(&this->list.head), disposer(disposer) {}

            removed_elements(const struct removed_elements&) = delete;

            // ── Destructor ──────────────────────────────────────────────────
            constexpr ~removed_elements() {
                unlink_between(&this->list.head, nullptr, this->disposer);
            }

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(
                const struct removed_elements&
            ) -> struct removed_elements& = delete;

            // ── Methods ─────────────────────────────────────────────────────
            // Takes the node after `prev` out of its list.
            constexpr void take_after(hook_type* const prev) noexcept {
                relink_after(this->tail, prev);
                this->tail = this->tail->links_.next;
                ++this->count;
            }
        };

        // ── Fields ──────────────────────────────────────────────────────────
        // Comes before the first element, and is in no element itself.
        hook_type head;

        // ── Static Methods (Private) ────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto value_of(
            hook_type* const node
        ) noexcept -> reference {
            return access::to_value(node);
        }

        // Moves the node after `from` to just after `to`.
        static constexpr void relink_after(
            hook_type* const to,
            hook_type* const from
        ) noexcept {
            hook_type* const moved = from->links_.next;
            from->links_.next = moved->links_.next;
            moved->links_.next = to->links_.next;
            to->links_.next = moved;
        }

        // Unlinks the nodes after `first` and before `last`, and disposes of
        // their elements. Each is done with before `disposer` gets it, as
        // `disposer` may destroy it.
        template<typename Disposer>
        static constexpr void unlink_between(
            hook_type* const first,
            hook_type* const last,
            Disposer& disposer
        ) noexcept {
            hook_type* current = std::exchange(first->links_.next, last);
            while (current != last) {
                hook_type* const node = current;
                current = std::exchange(node->links_.next, node);
                std::invoke(disposer, std::addressof(value_of(node)));
            }
        }

        // Merges two neighbouring sorted runs: the one from after `prev` up
        // to and including `mid`, and the one of at most `count` nodes after
        // `mid`. Returns the last node of the merged run. Every node stays
        // linked throughout, so none is lost if `comp` throws.
        template<typename Compare>
        static constexpr auto merge_runs(
            hook_type* prev,
            hook_type* mid,
            size_type count,
            Compare& comp
        ) -> hook_type* {
            while (
                prev != mid &&
                count != 0 &&
                mid->links_.next != nullptr
            ) {
                if (
                    std::invoke(
                        comp,
                        value_of(mid->links_.next),
                        value_of(prev->links_.next)
                    )
                ) {
                    relink_after(prev, mid);
                    --count;
                }
                prev = prev->links_.next;
            }

            for (; count != 0 && mid->links_.next != nullptr; --count) {
                mid = mid->links_.next;
            }
            return mid;
        }

        // Links the elements of `[first, last)` after `where`. Returns the
        // last one, or `where` if there are none.
        template<typename It, typename Sent>
        static constexpr auto insert_from(
            hook_type* const where,
            It first,
            const Sent last
        ) -> hook_type* {
            if (first == last) {
                return where;
            }

            // Linked in only at the end, so if an iterator throws, the list
            // is unchanged.
            intrusive_forward_list added;
            hook_type* tail = &added.head;
            for (; first != last; ++first) {
                reference value = *first;
                hook_type* const node = access::to_node(value);
                node->links_.next = nullptr;
                tail->links_.next = node;
                tail = node;
            }

            tail->links_.next = where->links_.next;
            where->links_.next = std::exchange(
                added.head.links_.next,
                nullptr
            );
            return tail;
        }

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr intrusive_forward_list() noexcept {
            this->head.links_.next = nullptr;
        }

        // Links the elements that the iterators refer to, which must be
        // existing objects of type `T`.
        template<detail::intrusive_forward_list::element_iterator<T> InputIt>
        constexpr intrusive_forward_list(
            InputIt first,
            InputIt last
        ) : intrusive_forward_list() {
            insert_from(&this->head, std::move(first), std::move(last));
        }

        template<detail::intrusive_forward_list::element_range<T> R>
        constexpr intrusive_forward_list(
            std::from_range_t,
            R&& range
        ) : intrusive_forward_list() {
            insert_from(
                &this->head,
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        // An element can't be in two lists with the same tag.
        intrusive_forward_list(const intrusive_forward_list&) = delete;

        constexpr intrusive_forward_list(
            intrusive_forward_list&& other
        ) noexcept : intrusive_forward_list() { this->swap(other); }

        // ── Destructor ──────────────────────────────────────────────────────
        // Takes linear time, to unlink every element.
        constexpr ~intrusive_forward_list() { this->clear(); }

        // ── Operators ───────────────────────────────────────────────────────
        auto operator=(
            const intrusive_forward_list&
        ) -> intrusive_forward_list& = delete;

        constexpr auto operator=(
            intrusive_forward_list&& other
        ) noexcept -> intrusive_forward_list& {
            if (this == std::addressof(other)) {
                return *this;
            }

            this->clear();
            this->swap(other);
            return *this;
        }

        // ── Static Methods ──────────────────────────────────────────────────
        // The position of `value`, which must be in a list, in constant time.
        [[nodiscard]]
        static constexpr auto iterator_to(
            reference value
        ) noexcept -> iterator { return iterator(access::to_node(value)); }

        [[nodiscard]]
        static constexpr auto iterator_to(
            const_reference value
        ) noexcept -> const_iterator {
            // A `const_iterator` never writes through its pointer; only a
            // non-const list does.
            return const_iterator(
                access::to_node(const_cast<reference>(value))
            );
        }

        // An iterator to a temporary would dangle.
        static auto iterator_to(const value_type&&) -> const_iterator = delete;

        // ── Methods ─────────────────────────────────────────────────────────
        // Unlinks the old elements first, so the new ones may be among them.
        template<detail::intrusive_forward_list::element_iterator<T> InputIt>
        constexpr void assign(InputIt first, InputIt last) {
            this->clear();
            insert_from(&this->head, std::move(first), std::move(last));
        }

        template<detail::intrusive_forward_list::element_range<T> R>
        constexpr void assign_range(R&& range) {
            this->clear();
            this->prepend_range(std::forward<R>(range));
        }

        // The position before the first element. It can't be dereferenced,
        // but elements can be inserted, erased or spliced after it.
        [[nodiscard]]
        constexpr auto before_begin() noexcept -> iterator {
            return iterator(&this->head);
        }

        [[nodiscard]]
        constexpr auto before_begin() const noexcept -> const_iterator {
            return const_iterator(const_cast<hook_type*>(&this->head));
        }

        [[nodiscard]]
        constexpr auto cbefore_begin() const noexcept -> const_iterator {
            return this->before_begin();
        }

        [[nodiscard]]
        constexpr auto begin() noexcept -> iterator {
            return iterator(this->head.links_.next);
        }

        [[nodiscard]]
        constexpr auto begin() const noexcept -> const_iterator {
            return const_iterator(this->head.links_.next);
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
            return this->head.links_.next == nullptr;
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

        constexpr void push_front(reference value) noexcept {
            this->insert_after(this->cbefore_begin(), value);
        }

        // Inserts the elements at the front, in the order they have in
        // `range`.
        template<detail::intrusive_forward_list::element_range<T> R>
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

        template<std::invocable<T*> Disposer>
        constexpr void pop_front_and_dispose(Disposer disposer) noexcept {
            this->erase_after_and_dispose(
                this->cbefore_begin(),
                std::move(disposer)
            );
        }

        // The `*_after` methods act just after `position`, which may be
        // `before_begin()` but not `end()`. Those that insert return the last
        // element inserted, or `position` if there are none.
        constexpr auto insert_after(
            const const_iterator position,
            reference value
        ) noexcept -> iterator {
            hook_type* const node = access::to_node(value);
            node->links_.next = std::exchange(
                position.node_->links_.next,
                node
            );
            return iterator(node);
        }

        template<detail::intrusive_forward_list::element_iterator<T> InputIt>
        constexpr auto insert_after(
            const const_iterator position,
            InputIt first,
            InputIt last
        ) -> iterator {
            return iterator(
                insert_from(
                    position.node_,
                    std::move(first),
                    std::move(last)
                )
            );
        }

        template<detail::intrusive_forward_list::element_range<T> R>
        constexpr auto insert_range_after(
            const const_iterator position,
            R&& range
        ) -> iterator {
            return iterator(
                insert_from(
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
            return this->erase_after_and_dispose(position, keep());
        }

        // Removes the elements between `position` and `last`, but neither of
        // those two, and returns `last`.
        constexpr auto erase_after(
            const const_iterator position,
            const const_iterator last
        ) noexcept -> iterator {
            return this->erase_after_and_dispose(position, last, keep());
        }

        template<std::invocable<T*> Disposer>
        constexpr auto erase_after_and_dispose(
            const const_iterator position,
            Disposer disposer
        ) noexcept -> iterator {
            hook_type* const last =
                position.node_->links_.next->links_.next;
            unlink_between(position.node_, last, disposer);
            return iterator(last);
        }

        template<std::invocable<T*> Disposer>
        constexpr auto erase_after_and_dispose(
            const const_iterator position,
            const const_iterator last,
            Disposer disposer
        ) noexcept -> iterator {
            // An empty range may have `position == last`.
            if (position != last) {
                unlink_between(position.node_, last.node_, disposer);
            }
            return iterator(last.node_);
        }

        constexpr void swap(intrusive_forward_list& other) noexcept {
            std::swap(this->head.links_.next, other.head.links_.next);
        }

        // Takes linear time, to unlink every element.
        constexpr void clear() noexcept { this->clear_and_dispose(keep()); }

        template<std::invocable<T*> Disposer>
        constexpr void clear_and_dispose(Disposer disposer) noexcept {
            unlink_between(&this->head, nullptr, disposer);
        }

        // Splicing moves elements from `other`, which stay linked throughout.
        // Splicing a whole list, which must not be this one, takes time
        // linear in its length.
        constexpr void splice_after(
            const const_iterator position,
            intrusive_forward_list& other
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
            intrusive_forward_list&& other
        ) noexcept {
            this->splice_after(position, other);
        }

        // Moves only the element after `it`.
        constexpr void splice_after(
            const const_iterator position,
            intrusive_forward_list&,
            const const_iterator it
        ) noexcept {
            if (position == it || position.node_ == it.node_->links_.next) {
                return;
            }
            relink_after(position.node_, it.node_);
        }

        constexpr void splice_after(
            const const_iterator position,
            intrusive_forward_list&& other,
            const const_iterator it
        ) noexcept {
            this->splice_after(position, other, it);
        }

        // Moves the elements between `first` and `last`, but neither of those
        // two. `position` must not be one of the elements moved.
        constexpr void splice_after(
            const const_iterator position,
            intrusive_forward_list&,
            const const_iterator first,
            const const_iterator last
        ) noexcept {
            if (first == last || first.node_->links_.next == last.node_) {
                return;
            }

            hook_type* tail = first.node_->links_.next;
            while (tail->links_.next != last.node_) {
                tail = tail->links_.next;
            }

            // Unlink before linking, as `position` may be `first` or `last`.
            hook_type* const moved = std::exchange(
                first.node_->links_.next,
                last.node_
            );
            tail->links_.next = std::exchange(
                position.node_->links_.next,
                moved
            );
        }

        constexpr void splice_after(
            const const_iterator position,
            intrusive_forward_list&& other,
            const const_iterator first,
            const const_iterator last
        ) noexcept {
            this->splice_after(position, other, first, last);
        }

        // Removes every element equal to `value`, and returns how many.
        constexpr auto remove(const_reference value) -> size_type {
            return this->remove_and_dispose(value, keep());
        }

        template<std::invocable<T*> Disposer>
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
        // many. If `pred` throws, those already found stay removed.
        template<std::predicate<T&> Predicate>
        constexpr auto remove_if(Predicate pred) -> size_type {
            return this->remove_and_dispose_if(std::move(pred), keep());
        }

        template<
            std::predicate<T&> Predicate,
            std::invocable<T*> Disposer
        >
        constexpr auto remove_and_dispose_if(
            Predicate pred,
            Disposer disposer
        ) -> size_type {
            removed_elements<Disposer> removed(disposer);
            hook_type* prev = &this->head;
            while (prev->links_.next != nullptr) {
                if (std::invoke(pred, value_of(prev->links_.next))) {
                    removed.take_after(prev);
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

        template<std::predicate<T&, T&> BinaryPredicate>
        constexpr auto unique(BinaryPredicate pred) -> size_type {
            return this->unique_and_dispose(std::move(pred), keep());
        }

        template<std::invocable<T*> Disposer>
        constexpr auto unique_and_dispose(Disposer disposer) -> size_type {
            return this->unique_and_dispose(
                std::equal_to<>(),
                std::move(disposer)
            );
        }

        template<
            std::predicate<T&, T&> BinaryPredicate,
            std::invocable<T*> Disposer
        >
        constexpr auto unique_and_dispose(
            BinaryPredicate pred,
            Disposer disposer
        ) -> size_type {
            if (this->empty()) {
                return 0;
            }

            removed_elements<Disposer> removed(disposer);
            hook_type* prev = this->head.links_.next;
            while (prev->links_.next != nullptr) {
                if (
                    std::invoke(
                        pred,
                        value_of(prev->links_.next),
                        value_of(prev)
                    )
                ) {
                    removed.take_after(prev);
                } else {
                    prev = prev->links_.next;
                }
            }
            return removed.count;
        }

        // Moves the elements of `other` into this list, keeping it sorted.
        // Both must already be sorted. Of equal elements, this list's come
        // first.
        constexpr void merge(intrusive_forward_list& other) {
            this->merge(other, std::less<>());
        }

        constexpr void merge(intrusive_forward_list&& other) {
            this->merge(other, std::less<>());
        }

        template<typename Compare>
        constexpr void merge(intrusive_forward_list& other, Compare comp) {
            if (this == std::addressof(other)) {
                return;
            }

            hook_type* prev = &this->head;
            while (prev->links_.next != nullptr && !other.empty()) {
                if (
                    std::invoke(
                        comp,
                        value_of(other.head.links_.next),
                        value_of(prev->links_.next)
                    )
                ) {
                    relink_after(prev, &other.head);
                }
                prev = prev->links_.next;
            }

            if (!other.empty()) {
                prev->links_.next = std::exchange(
                    other.head.links_.next,
                    nullptr
                );
            }
        }

        template<typename Compare>
        constexpr void merge(intrusive_forward_list&& other, Compare comp) {
            this->merge(other, std::move(comp));
        }

        // Sorts by relinking, without moving any element in memory, and keeps
        // equal elements in order.
        constexpr void sort() { this->sort(std::less<>()); }

        template<typename Compare>
        constexpr void sort(Compare comp) {
            // Merge neighbouring runs of 1 node, then 2, then 4, until a
            // single run holds the whole list.
            bool merged = true;
            for (size_type width = 1; merged; width *= 2) {
                merged = false;
                hook_type* prev = &this->head;
                while (prev->links_.next != nullptr) {
                    hook_type* mid = prev;
                    for (
                        size_type i = 0;
                        i < width && mid->links_.next != nullptr;
                        ++i
                    ) {
                        mid = mid->links_.next;
                    }

                    if (mid->links_.next == nullptr) {
                        break;
                    }
                    prev = merge_runs(prev, mid, width, comp);
                    merged = true;
                }
            }
        }

        constexpr void reverse() noexcept {
            hook_type* current = std::exchange(
                this->head.links_.next,
                nullptr
            );
            while (current != nullptr) {
                hook_type* const node = current;
                current = std::exchange(
                    node->links_.next,
                    this->head.links_.next
                );
                this->head.links_.next = node;
            }
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    // These give the default tag.
    template<std::input_iterator InputIt>
    intrusive_forward_list(InputIt, InputIt)
        -> intrusive_forward_list<std::iter_value_t<InputIt>>;

    template<std::ranges::input_range R>
    intrusive_forward_list(std::from_range_t, R&&)
        -> intrusive_forward_list<std::ranges::range_value_t<R>>;

    // ── Operators ───────────────────────────────────────────────────────────
    template<typename T, typename Tag>
    requires std::equality_comparable<T>
    [[nodiscard]]
    constexpr auto operator==(
        const intrusive_forward_list<T, Tag>& lhs,
        const intrusive_forward_list<T, Tag>& rhs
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
        const intrusive_forward_list<T, Tag>& lhs,
        const intrusive_forward_list<T, Tag>& rhs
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
        intrusive_forward_list<T, Tag>& lhs,
        intrusive_forward_list<T, Tag>& rhs
    ) noexcept {
        lhs.swap(rhs);
    }

    // Removes every element equal to `value`, and returns how many.
    template<typename T, typename Tag, typename U = T>
    constexpr auto erase(
        intrusive_forward_list<T, Tag>& list,
        const U& value
    ) -> typename intrusive_forward_list<T, Tag>::size_type {
        return list.remove_if([&](const auto& element) -> bool {
            return element == value;
        });
    }

    // Removes every element for which `pred` is true, and returns how many.
    template<typename T, typename Tag, typename Predicate>
    constexpr auto erase_if(
        intrusive_forward_list<T, Tag>& list,
        Predicate pred
    ) -> typename intrusive_forward_list<T, Tag>::size_type {
        return list.remove_if(std::move(pred));
    }
} // namespace containers

#endif // #ifndef CONTAINERS_INTRUSIVE_FORWARD_LIST_HPP
