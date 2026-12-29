#ifndef CONTAINERS_INTRUSIVE_AVL_TREE_HPP
#define CONTAINERS_INTRUSIVE_AVL_TREE_HPP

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
#include "containers/detail/intrusive_avl_tree/algorithms.hpp"
#include "containers/detail/intrusive_avl_tree/concepts.hpp"
#include "containers/detail/intrusive_avl_tree/const_iterator.hpp"
#include "containers/detail/intrusive_avl_tree/hook.hpp"
#include "containers/detail/intrusive_avl_tree/hook_access.hpp"
#include "containers/detail/intrusive_avl_tree/hook_base.hpp"
#include "containers/detail/intrusive_avl_tree/iterator.hpp"
#include "containers/detail/synth_three_way_fn.hpp"

namespace containers {
    // ── `class intrusive_avl_tree` Definition ───────────────────────────────
    // A sorted container of unique elements that links objects the caller
    // owns, instead of holding copies of them. `T` must publicly inherit
    // `intrusive_avl_tree_hook<Tag>`, which has the links. The tree never
    // allocates, copies, moves or destroys an element.
    //
    // The interface is that of `std::set<T, Compare>` as far as it makes sense
    // without owning the elements. The differences are:
    // - Inserting takes a `T&`, and links that object. There is no `emplace`,
    //   and no insertion from an initializer list.
    // - Erasing only unlinks an element. It can then be inserted again, here
    //   or elsewhere, so there are no node handles. `erase_and_dispose` and
    //   `clear_and_dispose` also pass each element to a function that can
    //   free it.
    // - The tree can be moved, but not copied.
    // - `iterator` allows changing an element. This must not change how it
    //   compares with the others.
    // - `iterator_to` gives the position of an element.
    //
    // An element must stay where it is in memory, and not be destroyed, until
    // it is erased or the tree is cleared or destroyed.
    //
    // The tree rebalances itself whenever an element is inserted or erased, so
    // that the heights of any element's two subtrees differ by at most one.
    // Finding, inserting and erasing all take logarithmic time, whatever the
    // order of insertion. Clearing or destroying the tree takes linear time,
    // because it unlinks every element.
    template<
        typename T,
        typename Compare = std::less<T>,
        typename Tag = void
    >
    class intrusive_avl_tree {
        static_assert(
            std::is_same_v<std::remove_cvref_t<T>, T>,
            "containers::intrusive_avl_tree: T must not be const, volatile or "
            "a reference"
        );

    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using key_type = T;

        using key_compare = Compare;

        using value_type = T;

        using value_compare = Compare;

        using tag_type = Tag;

        using hook_type = intrusive_avl_tree_hook<Tag>;

        using size_type = std::size_t;

        using difference_type = std::ptrdiff_t;

        using reference = value_type&;

        using const_reference = const value_type&;

        using pointer = value_type*;

        using const_pointer = const value_type*;

        using iterator = detail::intrusive_avl_tree::iterator<T, Tag>;

        using const_iterator =
            detail::intrusive_avl_tree::const_iterator<T, Tag>;

        using reverse_iterator = std::reverse_iterator<iterator>;

        using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using hook_base = detail::intrusive_avl_tree::hook_base;

        using algorithms = detail::intrusive_avl_tree::algorithms;

        using access = detail::intrusive_avl_tree::hook_access<T, Tag>;

        // ── `struct slot` Definition ────────────────────────────────────────
        // The place in the tree where an element belongs. `*link` is the node
        // of an equivalent element, or null if there is none and a new node
        // can go there, under `parent`.
        struct slot {
            // ── Fields ──────────────────────────────────────────────────────
            hook_base* parent;

            hook_base** link;
        };

        // ── `struct keep` Definition ────────────────────────────────────────
        // The disposer for elements that are only to be unlinked.
        struct keep {
            // ── Operators ───────────────────────────────────────────────────
            constexpr void operator()(const pointer) const noexcept {}
        };

        // ── Friends ─────────────────────────────────────────────────────────
        // `merge` takes elements from trees with other comparators.
        template<typename, typename, typename>
        friend class intrusive_avl_tree;

        // ── Fields ──────────────────────────────────────────────────────────
        [[no_unique_address]]
        key_compare comp;

        // The end position. It is in no element, and links to the root and the
        // last node, as `hook_base` describes.
        hook_base sentinel;

        // The first element's node, or `sentinel` if there are no elements.
        hook_base* first_node;

        size_type count_;

        // ── Methods (Private) ───────────────────────────────────────────────
        // Whether `lhs` is ordered before `rhs`.
        template<typename L, typename R>
        [[nodiscard]]
        constexpr auto precedes(const L& lhs, const R& rhs) const -> bool {
            return static_cast<bool>(this->comp(lhs, rhs));
        }

        [[nodiscard]]
        constexpr auto end_node() const noexcept -> hook_base* {
            // An iterator never writes through its pointer; only a non-const
            // tree does.
            return const_cast<hook_base*>(&this->sentinel);
        }

        // Finds the slot for `key`, from the root down.
        template<typename K>
        [[nodiscard]]
        constexpr auto find_slot(const K& key) -> slot {
            slot found{&this->sentinel, &this->sentinel.links_.left};
            while (*found.link != nullptr) {
                hook_base* const node = *found.link;
                if (this->precedes(key, access::to_value(node))) {
                    found = {node, &node->links_.left};
                } else if (this->precedes(access::to_value(node), key)) {
                    found = {node, &node->links_.right};
                } else {
                    break;
                }
            }
            return found;
        }

        // Finds the slot for `key`, trying just before `hint` first.
        template<typename K>
        [[nodiscard]]
        constexpr auto find_slot(hook_base* const hint, const K& key) -> slot {
            if (
                hint == &this->sentinel ||
                this->precedes(key, access::to_value(hint))
            ) {
                hook_base* const previous = algorithms::prev(hint);
                if (
                    previous == nullptr ||
                    this->precedes(access::to_value(previous), key)
                ) {
                    // `previous` is the last node to the left of `hint` if
                    // there is one, so nothing is to its right.
                    if (hint->links_.has_left()) {
                        return {previous, &previous->links_.right};
                    }
                    return {hint, &hint->links_.left};
                }
            }
            return this->find_slot(key);
        }

        // Puts a node with no links into an empty slot, without rebalancing.
        constexpr void link(
            const slot where,
            hook_base* const node
        ) noexcept {
            node->links_.parent = where.parent;
            *where.link = node;

            if (where.link == &this->first_node->links_.left) {
                this->first_node = node;
            }

            hook_base* const last = this->sentinel.links_.right;
            if (last == nullptr || where.link == &last->links_.right) {
                this->sentinel.links_.right = node;
            }
            ++this->count_;
        }

        // Rebalances `node`, one of whose subtrees has just grown or shrunk
        // by one, and then each node above it that this affects.
        constexpr void rebalance_from(hook_base* node) noexcept {
            while (node != &this->sentinel) {
                const int old_height = node->links_.height;
                node = algorithms::rebalance(node);
                if (node->links_.height == old_height) {
                    // Nothing changed for the nodes above.
                    return;
                }
                node = node->links_.parent;
            }
        }

        // Puts a node with no links into an empty slot.
        constexpr void attach(
            const slot where,
            hook_base* const node
        ) noexcept {
            this->link(where, node);
            this->rebalance_from(where.parent);
        }

        // Takes `node` out of the tree, and returns the node after it. Its
        // hook is then unlinked. Iterators to every other element stay valid.
        constexpr auto detach(hook_base* const node) noexcept -> hook_base* {
            hook_base* const following = algorithms::next(node);
            if (node == this->first_node) {
                this->first_node = following;
            }
            if (node == this->sentinel.links_.right) {
                this->sentinel.links_.right = algorithms::prev(node);
            }

            // The lowest node to have a subtree shrink.
            hook_base* shrunk = node->links_.parent;
            if (!node->links_.has_left()) {
                algorithms::replace(node, node->links_.right);
            } else if (!node->links_.has_right()) {
                algorithms::replace(node, node->links_.left);
            } else {
                // `following` is the first node to the right of `node`, so
                // nothing is to its left, and it can take `node`'s place.
                if (following == node->links_.right) {
                    shrunk = following;
                } else {
                    shrunk = following->links_.parent;
                    algorithms::replace(following, following->links_.right);
                    following->links_.right = node->links_.right;
                    following->links_.right->links_.parent = following;
                }
                algorithms::replace(node, following);
                following->links_.left = node->links_.left;
                following->links_.left->links_.parent = following;
                following->links_.height = node->links_.height;
            }

            *node = hook_base();
            --this->count_;
            this->rebalance_from(shrunk);
            return following;
        }

        // Forgets all nodes without unlinking them.
        constexpr void forget_nodes() noexcept {
            this->sentinel = hook_base();
            this->first_node = &this->sentinel;
            this->count_ = 0;
        }

        // Exchanges all nodes with `other`, but not the comparators. The two
        // sentinels stay where they are, so the roots are linked to their new
        // one.
        constexpr void swap_nodes(intrusive_avl_tree& other) noexcept {
            using std::swap;
            swap(this->sentinel, other.sentinel);
            swap(this->first_node, other.first_node);
            swap(this->count_, other.count_);
            this->adopt_root();
            other.adopt_root();
        }

        // Links the root, if there is one, back to this tree's sentinel.
        constexpr void adopt_root() noexcept {
            if (this->sentinel.links_.has_left()) {
                this->sentinel.links_.left->links_.parent = &this->sentinel;
            } else {
                this->first_node = &this->sentinel;
            }
        }

        // Links `value` into the slot found for it, unless the slot is taken.
        constexpr auto insert_at(
            const slot where,
            reference value
        ) noexcept -> std::pair<iterator, bool> {
            if (*where.link != nullptr) {
                return {iterator(*where.link), false};
            }

            hook_base* const node = access::to_node(value);
            this->attach(where, node);
            return {iterator(node), true};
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

        // The first node that is not before `key`.
        template<typename K>
        [[nodiscard]]
        constexpr auto lower_node(const K& key) const -> hook_base* {
            hook_base* result = this->end_node();
            hook_base* node = this->sentinel.links_.left;
            while (node != nullptr) {
                if (this->precedes(access::to_value(node), key)) {
                    node = node->links_.right;
                } else {
                    result = node;
                    node = node->links_.left;
                }
            }
            return result;
        }

        // The first node that is after `key`.
        template<typename K>
        [[nodiscard]]
        constexpr auto upper_node(const K& key) const -> hook_base* {
            hook_base* result = this->end_node();
            hook_base* node = this->sentinel.links_.left;
            while (node != nullptr) {
                if (this->precedes(key, access::to_value(node))) {
                    result = node;
                    node = node->links_.left;
                } else {
                    node = node->links_.right;
                }
            }
            return result;
        }

        template<typename K>
        [[nodiscard]]
        constexpr auto find_node(const K& key) const -> hook_base* {
            hook_base* const node = this->lower_node(key);
            if (
                node == this->end_node() ||
                this->precedes(key, access::to_value(node))
            ) {
                return this->end_node();
            }
            return node;
        }

        // Unlinks the elements equivalent to `key`, and returns how many.
        // `key` may be one of them, so it isn't used once they are disposed
        // of.
        template<typename K, typename Disposer>
        constexpr auto erase_key(
            const K& key,
            Disposer disposer
        ) -> size_type {
            const size_type old_count = this->count_;
            const const_iterator first(this->lower_node(key));
            const const_iterator last(this->upper_node(key));
            this->erase_and_dispose(first, last, std::ref(disposer));
            return old_count - this->count_;
        }

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr intrusive_avl_tree() noexcept(
            std::is_nothrow_default_constructible_v<key_compare> &&
            std::is_nothrow_copy_constructible_v<key_compare>
        ) : intrusive_avl_tree(key_compare()) {}

        constexpr explicit intrusive_avl_tree(
            const key_compare& comp
        ) noexcept(
            std::is_nothrow_copy_constructible_v<key_compare>
        ) : comp(comp), first_node(&this->sentinel), count_(0) {}

        template<detail::intrusive_avl_tree::element_iterator<T> InputIt>
        constexpr intrusive_avl_tree(
            InputIt first,
            InputIt last,
            const key_compare& comp = key_compare()
        ) : intrusive_avl_tree(comp) {
            this->insert_from(std::move(first), std::move(last));
        }

        template<detail::intrusive_avl_tree::element_range<T> R>
        constexpr intrusive_avl_tree(
            std::from_range_t,
            R&& range,
            const key_compare& comp = key_compare()
        ) : intrusive_avl_tree(comp) {
            this->insert_range(std::forward<R>(range));
        }

        // An element can't be in two trees through one hook.
        intrusive_avl_tree(const intrusive_avl_tree&) = delete;

        // Takes `other`'s elements, and leaves it empty. Copies the
        // comparator, so that `other` can still be used.
        constexpr intrusive_avl_tree(intrusive_avl_tree&& other) noexcept(
            std::is_nothrow_copy_constructible_v<key_compare>
        ) : intrusive_avl_tree(other.comp) {
            this->swap_nodes(other);
        }

        // ── Destructor ──────────────────────────────────────────────────────
        // Unlinks the elements, but doesn't destroy them.
        constexpr ~intrusive_avl_tree() { this->clear(); }

        // ── Operators ───────────────────────────────────────────────────────
        auto operator=(
            const intrusive_avl_tree&
        ) -> intrusive_avl_tree& = delete;

        // Unlinks this tree's elements and takes `other`'s.
        constexpr auto operator=(intrusive_avl_tree&& other) noexcept(
            std::is_nothrow_move_assignable_v<key_compare>
        ) -> intrusive_avl_tree& {
            if (this == std::addressof(other)) {
                return *this;
            }

            this->clear();
            this->comp = std::move(other.comp);
            this->swap_nodes(other);
            return *this;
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
            return iterator(this->first_node);
        }

        [[nodiscard]]
        constexpr auto begin() const noexcept -> const_iterator {
            return const_iterator(this->first_node);
        }

        [[nodiscard]]
        constexpr auto cbegin() const noexcept -> const_iterator {
            return this->begin();
        }

        [[nodiscard]]
        constexpr auto end() noexcept -> iterator {
            return iterator(this->end_node());
        }

        [[nodiscard]]
        constexpr auto end() const noexcept -> const_iterator {
            return const_iterator(this->end_node());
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

        // The position of `value`, which must be in this tree. Takes constant
        // time.
        [[nodiscard]]
        constexpr auto iterator_to(reference value) noexcept -> iterator {
            return iterator(access::to_node(value));
        }

        [[nodiscard]]
        constexpr auto iterator_to(
            const_reference value
        ) const noexcept -> const_iterator {
            // An iterator never writes through its pointer; only a non-const
            // tree does.
            return const_iterator(
                access::to_node(const_cast<reference>(value))
            );
        }

        [[nodiscard]]
        constexpr auto empty() const noexcept -> bool {
            return this->count_ == 0;
        }

        [[nodiscard]]
        constexpr auto size() const noexcept -> size_type {
            return this->count_;
        }

        // The most elements that iterator differences can count.
        [[nodiscard]]
        constexpr auto max_size() const noexcept -> size_type {
            return static_cast<size_type>(
                std::numeric_limits<difference_type>::max()
            ) / sizeof(value_type);
        }

        // Links `value` itself into the tree. It does nothing if an equivalent
        // element is already here. Returns the element that is here, and
        // whether it was inserted. If the comparator throws, nothing changes.
        //
        // `value` must not be linked through the same hook already, unless it
        // is in this tree.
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
                this->find_slot(hint.node_, value),
                value
            ).first;
        }

        // Elements that have an equivalent here already are left unlinked.
        template<detail::intrusive_avl_tree::element_iterator<T> InputIt>
        constexpr void insert(InputIt first, InputIt last) {
            this->insert_from(std::move(first), std::move(last));
        }

        template<detail::intrusive_avl_tree::element_range<T> R>
        constexpr void insert_range(R&& range) {
            this->insert_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        // Moves the elements of `source` that have no equivalent here into
        // this tree.
        template<typename OtherCompare>
        constexpr void merge(
            intrusive_avl_tree<T, OtherCompare, Tag>& source
        ) {
            hook_base* node = source.first_node;
            while (node != &source.sentinel) {
                const slot where = this->find_slot(
                    &this->sentinel,
                    access::to_value(node)
                );
                if (*where.link == nullptr) {
                    hook_base* const moved = node;
                    node = source.detach(moved);
                    this->attach(where, moved);
                } else {
                    node = algorithms::next(node);
                }
            }
        }

        template<typename OtherCompare>
        constexpr void merge(
            intrusive_avl_tree<T, OtherCompare, Tag>&& source
        ) {
            this->merge(source);
        }

        // Unlinks the element at `position`, which must exist, and returns the
        // one after it.
        constexpr auto erase(const iterator position) noexcept -> iterator {
            return iterator(this->detach(position.node_));
        }

        constexpr auto erase(
            const const_iterator position
        ) noexcept -> iterator {
            return iterator(this->detach(position.node_));
        }

        // Unlinks the elements of `[first, last)`, and returns `last`.
        constexpr auto erase(
            const const_iterator first,
            const const_iterator last
        ) noexcept -> iterator {
            return this->erase_and_dispose(first, last, keep());
        }

        // Unlinks the element equivalent to `key`, and returns how many were
        // unlinked. That may be another object than `key`. To erase a certain
        // object, use `erase(iterator_to(object))`.
        constexpr auto erase(const key_type& key) -> size_type {
            return this->erase_key(key, keep());
        }

        // A transparent comparator may find several elements equivalent to
        // `key`. This unlinks them all.
        template<typename K>
        requires detail::intrusive_avl_tree::transparent_key<
            K,
            Compare,
            const_iterator
        >
        constexpr auto erase(K&& key) -> size_type {
            return this->erase_key(key, keep());
        }

        // These do the same as `erase`, and call `disposer` with a pointer to
        // each element once it is unlinked. The disposer may destroy the
        // element. It must not throw or use the tree.
        template<std::invocable<T*> Disposer>
        constexpr auto erase_and_dispose(
            const iterator position,
            Disposer disposer
        ) noexcept -> iterator {
            return this->erase_and_dispose(
                const_iterator(position),
                std::ref(disposer)
            );
        }

        template<std::invocable<T*> Disposer>
        constexpr auto erase_and_dispose(
            const const_iterator position,
            Disposer disposer
        ) noexcept -> iterator {
            hook_base* const following = this->detach(position.node_);
            std::invoke(
                disposer,
                std::addressof(access::to_value(position.node_))
            );
            return iterator(following);
        }

        template<std::invocable<T*> Disposer>
        constexpr auto erase_and_dispose(
            const_iterator first,
            const const_iterator last,
            Disposer disposer
        ) noexcept -> iterator {
            if (first == this->cbegin() && last == this->cend()) {
                this->clear_and_dispose(std::ref(disposer));
                return this->end();
            }

            while (first != last) {
                first = this->erase_and_dispose(first, std::ref(disposer));
            }
            return iterator(last.node_);
        }

        template<std::invocable<T*> Disposer>
        constexpr auto erase_and_dispose(
            const key_type& key,
            Disposer disposer
        ) -> size_type {
            return this->erase_key(key, std::ref(disposer));
        }

        template<typename K, std::invocable<T*> Disposer>
        requires detail::intrusive_avl_tree::transparent_key<
            K,
            Compare,
            const_iterator
        >
        constexpr auto erase_and_dispose(
            K&& key,
            Disposer disposer
        ) -> size_type {
            return this->erase_key(key, std::ref(disposer));
        }

        // Iterators keep referring to the same elements, in the other tree.
        constexpr void swap(intrusive_avl_tree& other) noexcept(
            std::is_nothrow_swappable_v<key_compare>
        ) {
            using std::swap;
            swap(this->comp, other.comp);
            this->swap_nodes(other);
        }

        // Unlinks every element.
        constexpr void clear() noexcept { this->clear_and_dispose(keep()); }

        // Unlinks every element, and calls `disposer` with a pointer to each,
        // in order. It has the same limits as for `erase_and_dispose`.
        template<std::invocable<T*> Disposer>
        constexpr void clear_and_dispose(Disposer disposer) noexcept {
            hook_base* node = this->sentinel.links_.left;
            this->forget_nodes();
            while (node != nullptr) {
                if (node->links_.has_left()) {
                    // Rotate the left child up, so that in the end every node
                    // has only a right child, and is unlinked in order.
                    hook_base* const left = node->links_.left;
                    node->links_.left = left->links_.right;
                    left->links_.right = node;
                    node = left;
                } else {
                    hook_base* const unlinked = node;
                    node = node->links_.right;
                    *unlinked = hook_base();
                    std::invoke(
                        disposer,
                        std::addressof(access::to_value(unlinked))
                    );
                }
            }
        }

        // Each of these lookups also takes anything the comparator can
        // compare with an element, if the comparator is transparent. They look
        // for equivalent elements, not for `key` itself.
        [[nodiscard]]
        constexpr auto find(const key_type& key) -> iterator {
            return iterator(this->find_node(key));
        }

        [[nodiscard]]
        constexpr auto find(const key_type& key) const -> const_iterator {
            return const_iterator(this->find_node(key));
        }

        template<typename K>
        requires detail::intrusive_avl_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto find(const K& key) -> iterator {
            return iterator(this->find_node(key));
        }

        template<typename K>
        requires detail::intrusive_avl_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto find(const K& key) const -> const_iterator {
            return const_iterator(this->find_node(key));
        }

        [[nodiscard]]
        constexpr auto count(const key_type& key) const -> size_type {
            return this->contains(key) ? 1 : 0;
        }

        template<typename K>
        requires detail::intrusive_avl_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto count(const K& key) const -> size_type {
            const auto [first, last] = this->equal_range(key);
            return static_cast<size_type>(std::distance(first, last));
        }

        [[nodiscard]]
        constexpr auto contains(const key_type& key) const -> bool {
            return this->find_node(key) != this->end_node();
        }

        template<typename K>
        requires detail::intrusive_avl_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto contains(const K& key) const -> bool {
            return this->find_node(key) != this->end_node();
        }

        // The first element that is not before `key`.
        [[nodiscard]]
        constexpr auto lower_bound(const key_type& key) -> iterator {
            return iterator(this->lower_node(key));
        }

        [[nodiscard]]
        constexpr auto lower_bound(
            const key_type& key
        ) const -> const_iterator {
            return const_iterator(this->lower_node(key));
        }

        template<typename K>
        requires detail::intrusive_avl_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto lower_bound(const K& key) -> iterator {
            return iterator(this->lower_node(key));
        }

        template<typename K>
        requires detail::intrusive_avl_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto lower_bound(const K& key) const -> const_iterator {
            return const_iterator(this->lower_node(key));
        }

        // The first element that is after `key`.
        [[nodiscard]]
        constexpr auto upper_bound(const key_type& key) -> iterator {
            return iterator(this->upper_node(key));
        }

        [[nodiscard]]
        constexpr auto upper_bound(
            const key_type& key
        ) const -> const_iterator {
            return const_iterator(this->upper_node(key));
        }

        template<typename K>
        requires detail::intrusive_avl_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto upper_bound(const K& key) -> iterator {
            return iterator(this->upper_node(key));
        }

        template<typename K>
        requires detail::intrusive_avl_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto upper_bound(const K& key) const -> const_iterator {
            return const_iterator(this->upper_node(key));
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
        requires detail::intrusive_avl_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto equal_range(
            const K& key
        ) -> std::pair<iterator, iterator> {
            return {this->lower_bound(key), this->upper_bound(key)};
        }

        template<typename K>
        requires detail::intrusive_avl_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto equal_range(
            const K& key
        ) const -> std::pair<const_iterator, const_iterator> {
            return {this->lower_bound(key), this->upper_bound(key)};
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    template<
        std::input_iterator InputIt,
        typename Compare = std::less<std::iter_value_t<InputIt>>
    >
    intrusive_avl_tree(InputIt, InputIt, Compare = Compare())
        -> intrusive_avl_tree<std::iter_value_t<InputIt>, Compare>;

    template<
        std::ranges::input_range R,
        typename Compare = std::less<std::ranges::range_value_t<R>>
    >
    intrusive_avl_tree(std::from_range_t, R&&, Compare = Compare())
        -> intrusive_avl_tree<std::ranges::range_value_t<R>, Compare>;

    // ── Operators ───────────────────────────────────────────────────────────
    // Trees are compared by their elements, whatever their shapes.
    template<typename T, typename Compare, typename Tag>
    requires std::equality_comparable<T>
    [[nodiscard]]
    constexpr auto operator==(
        const intrusive_avl_tree<T, Compare, Tag>& lhs,
        const intrusive_avl_tree<T, Compare, Tag>& rhs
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
        const intrusive_avl_tree<T, Compare, Tag>& lhs,
        const intrusive_avl_tree<T, Compare, Tag>& rhs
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
        intrusive_avl_tree<T, Compare, Tag>& lhs,
        intrusive_avl_tree<T, Compare, Tag>& rhs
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
        intrusive_avl_tree<T, Compare, Tag>& container,
        Predicate pred
    ) -> typename intrusive_avl_tree<T, Compare, Tag>::size_type {
        const auto old_size = container.size();
        auto it = container.begin();
        while (it != container.end()) {
            if (pred(*it)) {
                it = container.erase(it);
            } else {
                ++it;
            }
        }
        return old_size - container.size();
    }
} // namespace containers

#endif // #ifndef CONTAINERS_INTRUSIVE_AVL_TREE_HPP
