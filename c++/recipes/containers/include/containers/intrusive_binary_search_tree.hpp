#ifndef CONTAINERS_INTRUSIVE_BINARY_SEARCH_TREE_HPP
#define CONTAINERS_INTRUSIVE_BINARY_SEARCH_TREE_HPP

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
#include "containers/detail/intrusive_binary_search_tree/concepts.hpp"
#include "containers/detail/intrusive_binary_search_tree/const_iterator.hpp"
#include "containers/detail/intrusive_binary_search_tree/hook.hpp"
#include "containers/detail/intrusive_binary_search_tree/iterator.hpp"
#include "containers/detail/intrusive_binary_search_tree/links.hpp"
#include "containers/detail/synth_three_way_fn.hpp"

namespace containers {
    // ── `class intrusive_binary_search_tree` Definition ─────────────────────
    // A sorted container of unique keys that links objects which already
    // exist, instead of making its own. `T` must publicly inherit
    // `intrusive_binary_search_tree_hook<Tag>`, which holds the links.
    //
    // The interface follows `std::set<T, Compare>`, except where that depends
    // on owning the elements:
    //
    // - The tree never allocates, copies, moves or destroys an element. It
    //   can be moved but not copied, and it has no `emplace` or node handles.
    //   Erasing an element only unlinks it, which is what `extract` is for in
    //   `std::set`.
    // - Whoever owns an element must keep it alive and in place while it is in
    //   the tree. The `_and_dispose` methods help to free elements.
    // - Elements can be changed through an iterator, but not in a way that
    //   changes their order.
    // - An object can be in only one tree for each `Tag` at a time. It must
    //   not be inserted in a second one.
    //
    // The tree doesn't rebalance itself, so its shape follows the order of
    // insertion. Where `std::set` takes logarithmic time, this takes time
    // proportional to the tree's height: logarithmic on average for keys
    // inserted in random order, but linear for keys inserted in sorted order.
    // No operation recurses, so a tall tree can't overflow the stack.
    template<
        typename T,
        typename Compare = std::less<T>,
        typename Tag = void
    >
    class intrusive_binary_search_tree {
    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using key_type = T;

        using key_compare = Compare;

        using value_type = T;

        using value_compare = Compare;

        using hook_type = intrusive_binary_search_tree_hook<Tag>;

        using size_type = std::size_t;

        using difference_type = std::ptrdiff_t;

        using reference = value_type&;

        using const_reference = const value_type&;

        using pointer = value_type*;

        using const_pointer = const value_type*;

        using iterator =
            detail::intrusive_binary_search_tree::iterator<T, Tag>;

        using const_iterator =
            detail::intrusive_binary_search_tree::const_iterator<T, Tag>;

        using reverse_iterator = std::reverse_iterator<iterator>;

        using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using links = detail::intrusive_binary_search_tree::links<hook_type>;

        // ── `struct slot` Definition ────────────────────────────────────────
        // The place in the tree where a key belongs. `*link` is the hook with
        // an equivalent key, or null if there is none and a new hook can go
        // there, under `parent`.
        struct slot {
            // ── Fields ──────────────────────────────────────────────────────
            hook_type* parent;

            hook_type** link;
        };

        // ── Friends ─────────────────────────────────────────────────────────
        // `merge` takes elements from trees with other comparators.
        template<typename, typename, typename>
        friend class intrusive_binary_search_tree;

        // ── Fields ──────────────────────────────────────────────────────────
        [[no_unique_address]]
        key_compare comp;

        // The end position. It is not part of an element, and links to the
        // root and the last hook, as `links` describes.
        hook_type sentinel;

        // The first element's hook, or `sentinel` if there are no elements.
        hook_type* first_hook;

        size_type count_;

        // ── Static Methods (Private) ────────────────────────────────────────
        // This casts a pointer, not a reference, because GCC 14 wouldn't let
        // the element be deleted in a constant expression after the latter.
        [[nodiscard]]
        static constexpr auto value_of(
            hook_type* const hook
        ) noexcept -> reference {
            return *static_cast<pointer>(hook);
        }

        [[nodiscard]]
        static constexpr auto hook_of(
            reference value
        ) noexcept -> hook_type* {
            return static_cast<hook_type*>(std::addressof(value));
        }

        // Puts the subtree `with`, which may be null, in the place of `hook`.
        static constexpr void replace(
            hook_type* const hook,
            hook_type* const with
        ) noexcept {
            hook_type* const parent = hook->links_.parent;
            if (hook == parent->links_.left) {
                parent->links_.left = with;
            } else {
                parent->links_.right = with;
            }

            if (with != nullptr) {
                with->links_.parent = parent;
            }
        }

        // ── Methods (Private) ───────────────────────────────────────────────
        // Whether `lhs` is ordered before `rhs`.
        template<typename U, typename V>
        [[nodiscard]]
        constexpr auto precedes(const U& lhs, const V& rhs) const -> bool {
            return static_cast<bool>(this->comp(lhs, rhs));
        }

        [[nodiscard]]
        constexpr auto end_hook() const noexcept -> hook_type* {
            // A const tree only gives this to const iterators, which never
            // write through it.
            return const_cast<hook_type*>(&this->sentinel);
        }

        // Finds the slot for `key`, from the root down.
        [[nodiscard]]
        constexpr auto find_slot(const key_type& key) -> slot {
            slot found{&this->sentinel, &this->sentinel.links_.left};
            while (*found.link != nullptr) {
                hook_type* const hook = *found.link;
                if (this->precedes(key, value_of(hook))) {
                    found = {hook, &hook->links_.left};
                } else if (this->precedes(value_of(hook), key)) {
                    found = {hook, &hook->links_.right};
                } else {
                    break;
                }
            }
            return found;
        }

        // Finds the slot for `key`, trying just before `hint` first.
        [[nodiscard]]
        constexpr auto find_slot(
            hook_type* const hint,
            const key_type& key
        ) -> slot {
            if (
                hint == &this->sentinel ||
                this->precedes(key, value_of(hint))
            ) {
                // Looking for a hook before the first would climb to the root.
                hook_type* const previous = hint == this->first_hook
                    ? nullptr
                    : links::prev(hint);
                if (
                    previous == nullptr ||
                    this->precedes(value_of(previous), key)
                ) {
                    // `previous` is the last hook under `hint`'s left child if
                    // there is one, so nothing is to its right.
                    if (hint->links_.has_left()) {
                        return {previous, &previous->links_.right};
                    }
                    return {hint, &hint->links_.left};
                }
            }
            return this->find_slot(key);
        }

        // Puts a hook with no links into an empty slot.
        constexpr void attach(
            const slot where,
            hook_type* const hook
        ) noexcept {
            hook->links_.parent = where.parent;
            *where.link = hook;

            if (where.link == &this->first_hook->links_.left) {
                this->first_hook = hook;
            }

            hook_type* const last = this->sentinel.links_.right;
            if (last == nullptr || where.link == &last->links_.right) {
                this->sentinel.links_.right = hook;
            }
            ++this->count_;
        }

        // Takes `hook` out of the tree, and returns the hook after it.
        constexpr auto detach(hook_type* const hook) noexcept -> hook_type* {
            hook_type* const following = links::next(hook);
            if (hook == this->first_hook) {
                this->first_hook = following;
            }
            if (hook == this->sentinel.links_.right) {
                this->sentinel.links_.right = links::prev(hook);
            }

            hook_type* const left = hook->links_.left;
            hook_type* const right = hook->links_.right;
            if (left == nullptr) {
                replace(hook, right);
            } else if (right == nullptr) {
                replace(hook, left);
            } else {
                // `following` is the first hook under `right`, so nothing is
                // to its left, and it can take `hook`'s place.
                if (following != right) {
                    replace(following, following->links_.right);
                    following->links_.right = right;
                    right->links_.parent = following;
                }
                replace(hook, following);
                following->links_.left = left;
                left->links_.parent = following;
            }

            hook->links_ = links();
            --this->count_;
            return following;
        }

        // Exchanges all elements with `other`, but not the comparators. The
        // two sentinels stay where they are, so the roots are linked to their
        // new one.
        constexpr void swap_hooks(
            intrusive_binary_search_tree& other
        ) noexcept {
            using std::swap;
            swap(this->sentinel.links_, other.sentinel.links_);
            swap(this->first_hook, other.first_hook);
            swap(this->count_, other.count_);
            this->adopt_root();
            other.adopt_root();
        }

        // Links the root, if there is one, back to this tree's sentinel.
        constexpr void adopt_root() noexcept {
            if (this->sentinel.links_.has_left()) {
                this->sentinel.links_.left->links_.parent = &this->sentinel;
            } else {
                this->first_hook = &this->sentinel;
            }
        }

        // Links `value` in the slot found for it, unless the slot is taken.
        constexpr auto insert_at(
            const slot where,
            reference value
        ) noexcept -> std::pair<iterator, bool> {
            if (*where.link != nullptr) {
                return {iterator(*where.link), false};
            }

            hook_type* const hook = hook_of(value);
            this->attach(where, hook);
            return {iterator(hook), true};
        }

        // Inserts the elements of `[first, last)`. Trying the end first makes
        // this take linear time if they are sorted and come after every
        // element already here.
        template<typename It, typename Sent>
        constexpr void insert_from(It first, const Sent last) {
            for (; first != last; ++first) {
                reference value = *first;
                this->insert_at(
                    this->find_slot(&this->sentinel, value),
                    value
                );
            }
        }

        // The first hook that is not before `key`.
        template<typename K>
        [[nodiscard]]
        constexpr auto lower_hook(const K& key) const -> hook_type* {
            hook_type* result = this->end_hook();
            hook_type* hook = this->sentinel.links_.left;
            while (hook != nullptr) {
                if (this->precedes(value_of(hook), key)) {
                    hook = hook->links_.right;
                } else {
                    result = hook;
                    hook = hook->links_.left;
                }
            }
            return result;
        }

        // The first hook that is after `key`.
        template<typename K>
        [[nodiscard]]
        constexpr auto upper_hook(const K& key) const -> hook_type* {
            hook_type* result = this->end_hook();
            hook_type* hook = this->sentinel.links_.left;
            while (hook != nullptr) {
                if (this->precedes(key, value_of(hook))) {
                    result = hook;
                    hook = hook->links_.left;
                } else {
                    hook = hook->links_.right;
                }
            }
            return result;
        }

        template<typename K>
        [[nodiscard]]
        constexpr auto find_hook(const K& key) const -> hook_type* {
            hook_type* const hook = this->lower_hook(key);
            if (
                hook == this->end_hook() ||
                this->precedes(key, value_of(hook))
            ) {
                return this->end_hook();
            }
            return hook;
        }

        // Removes the elements equivalent to `key`, passes each to `dispose`,
        // and returns how many there were. `key` may be one of them, so it
        // isn't used once the first is disposed of.
        template<typename K, typename Disposer>
        constexpr auto erase_key(
            const K& key,
            Disposer& dispose
        ) -> size_type {
            const size_type old_count = this->count_;
            const const_iterator first(this->lower_hook(key));
            const const_iterator last(this->upper_hook(key));
            this->erase_and_dispose(first, last, std::ref(dispose));
            return old_count - this->count_;
        }

        // The disposer for methods that only unlink elements.
        static constexpr void keep(const pointer) noexcept {}

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr intrusive_binary_search_tree() noexcept(
            std::is_nothrow_default_constructible_v<key_compare> &&
            std::is_nothrow_copy_constructible_v<key_compare>
        ) : intrusive_binary_search_tree(key_compare()) {}

        constexpr explicit intrusive_binary_search_tree(
            const key_compare& comp
        ) noexcept(
            std::is_nothrow_copy_constructible_v<key_compare>
        ) : comp(comp), first_hook(&this->sentinel), count_(0) {
            // This isn't checked in the class itself, so that a type can have
            // a tree of its own objects as a member.
            static_assert(
                std::derived_from<T, hook_type>,
                "containers::intrusive_binary_search_tree: T must publicly "
                "inherit intrusive_binary_search_tree_hook<Tag>"
            );
        }

        // Links the objects of the range themselves, not copies of them.
        template<detail::intrusive_binary_search_tree::element_iterator<
            T
        > InputIt>
        constexpr intrusive_binary_search_tree(
            InputIt first,
            InputIt last,
            const key_compare& comp = key_compare()
        ) : intrusive_binary_search_tree(comp) {
            this->insert_from(std::move(first), std::move(last));
        }

        template<detail::intrusive_binary_search_tree::element_range<T> R>
        constexpr intrusive_binary_search_tree(
            std::from_range_t,
            R&& range,
            const key_compare& comp = key_compare()
        ) : intrusive_binary_search_tree(comp) {
            this->insert_range(std::forward<R>(range));
        }

        constexpr intrusive_binary_search_tree(
            const intrusive_binary_search_tree&
        ) = delete;

        // Copies the comparator, so that `other` can still be used.
        constexpr intrusive_binary_search_tree(
            intrusive_binary_search_tree&& other
        ) noexcept(
            std::is_nothrow_copy_constructible_v<key_compare>
        ) : intrusive_binary_search_tree(other.comp) {
            this->swap_hooks(other);
        }

        // ── Destructor ──────────────────────────────────────────────────────
        // Unlinks every element, so elements still in the tree must outlive
        // it.
        constexpr ~intrusive_binary_search_tree() { this->clear(); }

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const intrusive_binary_search_tree&
        ) -> intrusive_binary_search_tree& = delete;

        // Unlinks the elements that were here.
        constexpr auto operator=(
            intrusive_binary_search_tree&& other
        ) noexcept(
            std::is_nothrow_move_assignable_v<key_compare>
        ) -> intrusive_binary_search_tree& {
            if (this == std::addressof(other)) {
                return *this;
            }

            this->clear();
            this->comp = std::move(other.comp);
            this->swap_hooks(other);
            return *this;
        }

        // ── Static Methods ──────────────────────────────────────────────────
        // The position of `value`, which must be in a tree of this type. This
        // takes constant time.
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
            return const_iterator(hook_of(const_cast<reference>(value)));
        }

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto key_comp() const -> key_compare { return this->comp; }

        [[nodiscard]]
        constexpr auto value_comp() const -> value_compare {
            return this->comp;
        }

        // Iterators visit the elements in order.
        [[nodiscard]]
        constexpr auto begin() noexcept -> iterator {
            return iterator(this->first_hook);
        }

        [[nodiscard]]
        constexpr auto begin() const noexcept -> const_iterator {
            return const_iterator(this->first_hook);
        }

        [[nodiscard]]
        constexpr auto cbegin() const noexcept -> const_iterator {
            return this->begin();
        }

        [[nodiscard]]
        constexpr auto end() noexcept -> iterator {
            return iterator(this->end_hook());
        }

        [[nodiscard]]
        constexpr auto end() const noexcept -> const_iterator {
            return const_iterator(this->end_hook());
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
            return this->count_ == 0;
        }

        [[nodiscard]]
        constexpr auto size() const noexcept -> size_type {
            return this->count_;
        }

        // The most elements that could exist, and that iterator differences
        // can still count.
        [[nodiscard]]
        constexpr auto max_size() const noexcept -> size_type {
            return static_cast<size_type>(
                std::numeric_limits<difference_type>::max()
            ) / sizeof(value_type);
        }

        // Inserting links `value` itself, unless an equivalent key is already
        // here. It returns the element with that key, and whether it was
        // inserted. If the comparator throws, the tree is unchanged.
        constexpr auto insert(reference value) -> std::pair<iterator, bool> {
            return this->insert_at(this->find_slot(value), value);
        }

        // A hint is the position to try inserting before. It only affects
        // how long inserting takes.
        constexpr auto insert(
            const const_iterator hint,
            reference value
        ) -> iterator {
            return this->insert_at(
                this->find_slot(hint.hook_, value),
                value
            ).first;
        }

        template<detail::intrusive_binary_search_tree::element_iterator<
            T
        > InputIt>
        constexpr void insert(InputIt first, InputIt last) {
            this->insert_from(std::move(first), std::move(last));
        }

        template<detail::intrusive_binary_search_tree::element_range<T> R>
        constexpr void insert_range(R&& range) {
            this->insert_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        // Moves the elements of `source` whose keys aren't here into this
        // tree.
        template<typename OtherCompare>
        constexpr void merge(
            intrusive_binary_search_tree<T, OtherCompare, Tag>& source
        ) {
            hook_type* hook = source.first_hook;
            while (hook != &source.sentinel) {
                const slot where = this->find_slot(
                    &this->sentinel,
                    value_of(hook)
                );
                if (*where.link == nullptr) {
                    hook_type* const moved = hook;
                    hook = source.detach(moved);
                    this->attach(where, moved);
                } else {
                    hook = links::next(hook);
                }
            }
        }

        template<typename OtherCompare>
        constexpr void merge(
            intrusive_binary_search_tree<T, OtherCompare, Tag>&& source
        ) {
            this->merge(source);
        }

        // Erasing only unlinks elements. Iterators to every other element stay
        // valid.
        //
        // Removes the element at `position`, which must exist, and returns
        // the one after it.
        constexpr auto erase(const iterator position) noexcept -> iterator {
            return iterator(this->detach(position.hook_));
        }

        constexpr auto erase(
            const const_iterator position
        ) noexcept -> iterator {
            return iterator(this->detach(position.hook_));
        }

        // Removes the elements of `[first, last)`, and returns `last`.
        constexpr auto erase(
            const const_iterator first,
            const const_iterator last
        ) noexcept -> iterator {
            return this->erase_and_dispose(first, last, keep);
        }

        // Removes the element equivalent to `key`, and returns how many were
        // removed. To remove `key` itself, erase `iterator_to(key)`.
        constexpr auto erase(const key_type& key) -> size_type {
            return this->erase_key(key, keep);
        }

        // A transparent comparator may find several elements equivalent to
        // `key`. This removes them all.
        template<typename K>
        requires detail::intrusive_binary_search_tree::transparent_key<
            K,
            Compare,
            const_iterator
        >
        constexpr auto erase(K&& key) -> size_type {
            return this->erase_key(key, keep);
        }

        // These erase like the methods above, and call `dispose` with a
        // pointer to each element once it is unlinked, so it may destroy the
        // element. It must not throw.
        template<
            detail::intrusive_binary_search_tree::disposer_for<T> Disposer
        >
        constexpr auto erase_and_dispose(
            const iterator position,
            Disposer dispose
        ) -> iterator {
            return this->erase_and_dispose(
                const_iterator(position),
                std::ref(dispose)
            );
        }

        template<
            detail::intrusive_binary_search_tree::disposer_for<T> Disposer
        >
        constexpr auto erase_and_dispose(
            const const_iterator position,
            Disposer dispose
        ) -> iterator {
            hook_type* const following = this->detach(position.hook_);
            std::invoke(dispose, std::addressof(value_of(position.hook_)));
            return iterator(following);
        }

        template<
            detail::intrusive_binary_search_tree::disposer_for<T> Disposer
        >
        constexpr auto erase_and_dispose(
            const_iterator first,
            const const_iterator last,
            Disposer dispose
        ) -> iterator {
            while (first != last) {
                first = this->erase_and_dispose(first, std::ref(dispose));
            }
            return iterator(last.hook_);
        }

        template<
            detail::intrusive_binary_search_tree::disposer_for<T> Disposer
        >
        constexpr auto erase_and_dispose(
            const key_type& key,
            Disposer dispose
        ) -> size_type {
            return this->erase_key(key, dispose);
        }

        template<
            typename K,
            detail::intrusive_binary_search_tree::disposer_for<T> Disposer
        >
        requires detail::intrusive_binary_search_tree::transparent_key<
            K,
            Compare,
            const_iterator
        >
        constexpr auto erase_and_dispose(
            K&& key,
            Disposer dispose
        ) -> size_type {
            return this->erase_key(key, dispose);
        }

        constexpr void swap(intrusive_binary_search_tree& other) noexcept(
            std::is_nothrow_swappable_v<key_compare>
        ) {
            using std::swap;
            swap(this->comp, other.comp);
            this->swap_hooks(other);
        }

        // Unlinks every element. Unlike in containers that own their elements,
        // this can't be skipped when the tree is destroyed.
        constexpr void clear() noexcept { this->clear_and_dispose(keep); }

        // Unlinks every element, in order, and calls `dispose` with a pointer
        // to each once it is unlinked. It must not throw. This takes linear
        // time, because nothing is to the left of the first element.
        template<
            detail::intrusive_binary_search_tree::disposer_for<T> Disposer
        >
        constexpr void clear_and_dispose(Disposer dispose) {
            this->erase_and_dispose(
                this->cbegin(),
                this->cend(),
                std::ref(dispose)
            );
        }

        // Each of these lookups also takes anything the comparator can
        // compare with a key, if the comparator is transparent.
        [[nodiscard]]
        constexpr auto find(const key_type& key) -> iterator {
            return iterator(this->find_hook(key));
        }

        [[nodiscard]]
        constexpr auto find(const key_type& key) const -> const_iterator {
            return const_iterator(this->find_hook(key));
        }

        template<typename K>
        requires detail::intrusive_binary_search_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto find(const K& key) -> iterator {
            return iterator(this->find_hook(key));
        }

        template<typename K>
        requires detail::intrusive_binary_search_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto find(const K& key) const -> const_iterator {
            return const_iterator(this->find_hook(key));
        }

        [[nodiscard]]
        constexpr auto count(const key_type& key) const -> size_type {
            return this->contains(key) ? 1 : 0;
        }

        template<typename K>
        requires detail::intrusive_binary_search_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto count(const K& key) const -> size_type {
            const auto [first, last] = this->equal_range(key);
            return static_cast<size_type>(std::distance(first, last));
        }

        [[nodiscard]]
        constexpr auto contains(const key_type& key) const -> bool {
            return this->find_hook(key) != this->end_hook();
        }

        template<typename K>
        requires detail::intrusive_binary_search_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto contains(const K& key) const -> bool {
            return this->find_hook(key) != this->end_hook();
        }

        // The first element that is not before `key`.
        [[nodiscard]]
        constexpr auto lower_bound(const key_type& key) -> iterator {
            return iterator(this->lower_hook(key));
        }

        [[nodiscard]]
        constexpr auto lower_bound(
            const key_type& key
        ) const -> const_iterator {
            return const_iterator(this->lower_hook(key));
        }

        template<typename K>
        requires detail::intrusive_binary_search_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto lower_bound(const K& key) -> iterator {
            return iterator(this->lower_hook(key));
        }

        template<typename K>
        requires detail::intrusive_binary_search_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto lower_bound(const K& key) const -> const_iterator {
            return const_iterator(this->lower_hook(key));
        }

        // The first element that is after `key`.
        [[nodiscard]]
        constexpr auto upper_bound(const key_type& key) -> iterator {
            return iterator(this->upper_hook(key));
        }

        [[nodiscard]]
        constexpr auto upper_bound(
            const key_type& key
        ) const -> const_iterator {
            return const_iterator(this->upper_hook(key));
        }

        template<typename K>
        requires detail::intrusive_binary_search_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto upper_bound(const K& key) -> iterator {
            return iterator(this->upper_hook(key));
        }

        template<typename K>
        requires detail::intrusive_binary_search_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto upper_bound(const K& key) const -> const_iterator {
            return const_iterator(this->upper_hook(key));
        }

        // The elements equivalent to `key`, as a first and last position.
        [[nodiscard]]
        constexpr auto equal_range(
            const key_type& key
        ) -> std::pair<iterator, iterator> {
            return {this->lower_bound(key), this->upper_bound(key)};
        }

        [[nodiscard]]
        constexpr auto equal_range(
            const key_type& key
        ) const -> std::pair<const_iterator, const_iterator> {
            return {this->lower_bound(key), this->upper_bound(key)};
        }

        template<typename K>
        requires detail::intrusive_binary_search_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto equal_range(
            const K& key
        ) -> std::pair<iterator, iterator> {
            return {this->lower_bound(key), this->upper_bound(key)};
        }

        template<typename K>
        requires detail::intrusive_binary_search_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto equal_range(
            const K& key
        ) const -> std::pair<const_iterator, const_iterator> {
            return {this->lower_bound(key), this->upper_bound(key)};
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    // These give a tree with the default tag.
    template<
        std::input_iterator InputIt,
        typename Compare = std::less<std::iter_value_t<InputIt>>
    >
    intrusive_binary_search_tree(InputIt, InputIt, Compare = Compare())
        -> intrusive_binary_search_tree<std::iter_value_t<InputIt>, Compare>;

    template<
        std::ranges::input_range R,
        typename Compare = std::less<std::ranges::range_value_t<R>>
    >
    intrusive_binary_search_tree(std::from_range_t, R&&, Compare = Compare())
        -> intrusive_binary_search_tree<
            std::ranges::range_value_t<R>,
            Compare
        >;

    // ── Operators ───────────────────────────────────────────────────────────
    // Trees are compared by their elements, whatever their shapes.
    template<typename T, typename Compare, typename Tag>
    requires std::equality_comparable<T>
    [[nodiscard]]
    constexpr auto operator==(
        const intrusive_binary_search_tree<T, Compare, Tag>& lhs,
        const intrusive_binary_search_tree<T, Compare, Tag>& rhs
    ) -> bool {
        return lhs.size() == rhs.size() &&
            std::equal(lhs.begin(), lhs.end(), rhs.begin());
    }

    // Compares element by element. Elements are ordered with `<=>` when they
    // have it, and otherwise with `<`, not with the trees' comparator.
    template<typename T, typename Compare, typename Tag>
    requires requires(const T& value) {
        { value < value } -> std::convertible_to<bool>;
    }
    [[nodiscard]]
    constexpr auto operator<=>(
        const intrusive_binary_search_tree<T, Compare, Tag>& lhs,
        const intrusive_binary_search_tree<T, Compare, Tag>& rhs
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
    template<typename T, typename Compare, typename Tag>
    constexpr void swap(
        intrusive_binary_search_tree<T, Compare, Tag>& lhs,
        intrusive_binary_search_tree<T, Compare, Tag>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }

    // Unlinks every element for which `pred` is true, and returns how many.
    template<
        typename T,
        typename Compare,
        typename Tag,
        typename Predicate
    >
    constexpr auto erase_if(
        intrusive_binary_search_tree<T, Compare, Tag>& container,
        Predicate pred
    ) -> typename intrusive_binary_search_tree<T, Compare, Tag>::size_type {
        const auto old_size = container.size();
        auto it = container.cbegin();
        while (it != container.cend()) {
            if (pred(*it)) {
                it = container.erase(it);
            } else {
                ++it;
            }
        }
        return old_size - container.size();
    }
} // namespace containers

#endif // #ifndef CONTAINERS_INTRUSIVE_BINARY_SEARCH_TREE_HPP
