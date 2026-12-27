#ifndef CONTAINERS_MAP_HPP
#define CONTAINERS_MAP_HPP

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
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>

// Local Includes
#include "containers/detail/map/concepts.hpp"
#include "containers/detail/map/const_iterator.hpp"
#include "containers/detail/map/insert_return.hpp"
#include "containers/detail/map/iterator.hpp"
#include "containers/detail/map/node.hpp"
#include "containers/detail/map/node_base.hpp"
#include "containers/detail/map/node_handle.hpp"
#include "containers/detail/synth_three_way_fn.hpp"

namespace containers {
    // ── `class map` Definition ──────────────────────────────────────────────
    // A container of unique keys, each with a value of type `T`, sorted by
    // key. It has the interface of C++26's
    // `std::map<Key, T, Compare, Allocator>`. `std::multimap` has no
    // counterpart here, so `merge` only takes maps.
    //
    // The elements are in a red-black tree, whose height is at most about
    // twice the least possible. Finding, inserting and erasing by key all take
    // logarithmic time, and erasing at an iterator takes constant time on
    // average.
    template<
        typename Key,
        typename T,
        typename Compare = std::less<Key>,
        typename Allocator = std::allocator<std::pair<const Key, T>>
    >
    class map {
        static_assert(
            std::is_same_v<
                typename Allocator::value_type,
                std::pair<const Key, T>
            >,
            "containers::map: Allocator::value_type must be "
            "std::pair<const Key, T>"
        );

    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using key_type = Key;

        using mapped_type = T;

        using value_type = std::pair<const Key, T>;

        using key_compare = Compare;

        using allocator_type = Allocator;

        using size_type = std::size_t;

        using difference_type = std::ptrdiff_t;

        using reference = value_type&;

        using const_reference = const value_type&;

        using pointer = std::allocator_traits<allocator_type>::pointer;

        using const_pointer =
            std::allocator_traits<allocator_type>::const_pointer;

        using iterator = detail::map::iterator<value_type, allocator_type>;

        using const_iterator =
            detail::map::const_iterator<value_type, allocator_type>;

        using reverse_iterator = std::reverse_iterator<iterator>;

        using const_reverse_iterator = std::reverse_iterator<const_iterator>;

        using node_type = detail::map::node_handle<Key, T, Allocator>;

        using insert_return_type =
            detail::map::insert_return<iterator, node_type>;

        // ── `class value_compare` Definition ────────────────────────────────
        // Orders elements by their keys. Only a map can make one.
        class value_compare {
        protected:
            // ── Friends ─────────────────────────────────────────────────────
            friend class map;

            // ── Fields ──────────────────────────────────────────────────────
            [[no_unique_address]]
            Compare comp;

            // ── Constructor (Protected) ─────────────────────────────────────
            constexpr value_compare(Compare comp) : comp(std::move(comp)) {}

        public:
            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            constexpr auto operator()(
                const value_type& lhs,
                const value_type& rhs
            ) const -> bool {
                return this->comp(lhs.first, rhs.first);
            }
        };

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using alloc_traits = std::allocator_traits<allocator_type>;

        using node_base = detail::map::node_base;

        using map_node = detail::map::node<value_type>;

        using node_allocator_type =
            alloc_traits::template rebind_alloc<map_node>;

        using node_alloc_traits = std::allocator_traits<node_allocator_type>;

        using node_pointer = node_alloc_traits::pointer;

        // ── `struct slot` Definition ────────────────────────────────────────
        // The place in the map where a key belongs. `*link` is the node with
        // an equivalent key, or null if there is none and a new node can go
        // there, under `parent`.
        struct slot {
            // ── Fields ──────────────────────────────────────────────────────
            node_base* parent;

            node_base** link;
        };

        // ── Friends ─────────────────────────────────────────────────────────
        // `merge` takes nodes from maps with other comparators.
        template<typename, typename, typename, typename>
        friend class map;

        // ── Fields ──────────────────────────────────────────────────────────
        [[no_unique_address]]
        key_compare comp;

        [[no_unique_address]]
        allocator_type alloc;

        // The end position. It holds no value, and links to the root and the
        // last node, as `node_base` describes.
        node_base sentinel;

        // The first element's node, or `sentinel` if there are no elements.
        node_base* first_node;

        size_type count_;

        // ── Static Methods (Private) ────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto value_of(
            node_base* const node
        ) noexcept -> reference {
            return static_cast<map_node*>(node)->value;
        }

        [[nodiscard]]
        static constexpr auto key_of(
            node_base* const node
        ) noexcept -> const key_type& {
            return value_of(node).first;
        }

        // The key in what an element is to be made from, if they hold it.
        template<typename First, typename Second>
        [[nodiscard]]
        static constexpr auto held_key(
            const std::pair<First, Second>& value
        ) noexcept -> const key_type& {
            return value.first;
        }

        template<typename Second>
        [[nodiscard]]
        static constexpr auto held_key(
            const key_type& key,
            const Second&
        ) noexcept -> const key_type& {
            return key;
        }

        // ── Methods (Private) ───────────────────────────────────────────────
        // Whether `lhs` is ordered before `rhs`.
        template<typename Lhs, typename Rhs>
        [[nodiscard]]
        constexpr auto precedes(const Lhs& lhs, const Rhs& rhs) const -> bool {
            return static_cast<bool>(this->comp(lhs, rhs));
        }

        [[nodiscard]]
        constexpr auto end_node() const noexcept -> node_base* {
            // An iterator never writes through its pointer; only a non-const
            // map does.
            return const_cast<node_base*>(&this->sentinel);
        }

        // Finds the slot for `key`, from the root down.
        template<typename K>
        [[nodiscard]]
        constexpr auto find_slot(const K& key) -> slot {
            slot found{&this->sentinel, &this->sentinel.left};
            while (*found.link != nullptr) {
                node_base* const node = *found.link;
                if (this->precedes(key, key_of(node))) {
                    found = {node, &node->left};
                } else if (this->precedes(key_of(node), key)) {
                    found = {node, &node->right};
                } else {
                    break;
                }
            }
            return found;
        }

        // Finds the slot for `key`, trying just before `hint` first. A null
        // `hint` means there is none.
        template<typename K>
        [[nodiscard]]
        constexpr auto find_slot(node_base* const hint, const K& key) -> slot {
            if (hint == nullptr) {
                return this->find_slot(key);
            }

            if (
                hint == &this->sentinel ||
                this->precedes(key, key_of(hint))
            ) {
                node_base* const previous = hint->prev();
                if (
                    previous == nullptr ||
                    this->precedes(key_of(previous), key)
                ) {
                    // `previous` is the last node under `hint->left` if there
                    // is one, so nothing is to its right.
                    if (hint->has_left()) {
                        return {previous, &previous->right};
                    }
                    return {hint, &hint->left};
                }
            }
            return this->find_slot(key);
        }

        // Puts a node with no links into an empty slot, without rebalancing.
        constexpr void link(
            const slot where,
            node_base* const node
        ) noexcept {
            node->parent = where.parent;
            *where.link = node;

            if (where.link == &this->first_node->left) {
                this->first_node = node;
            }

            node_base* const last = this->sentinel.right;
            if (last == nullptr || where.link == &last->right) {
                this->sentinel.right = node;
            }
            ++this->count_;
        }

        // Puts a node with no links into an empty slot.
        constexpr void attach(
            const slot where,
            node_base* const node
        ) noexcept {
            this->link(where, node);
            node->rebalance_inserted();
        }

        // Takes `node` out of the map, and returns the node after it. Every
        // other element stays in its own node, so iterators to them stay
        // valid.
        constexpr auto detach(node_base* const node) noexcept -> node_base* {
            node_base* const following = node->next();
            if (node == this->first_node) {
                this->first_node = following;
            }
            if (node == this->sentinel.right) {
                this->sentinel.right = node->prev();
            }

            // The node that moves up to fill the gap, which may be null, its
            // new parent, and the color that is lost from their path.
            node_base* child;
            node_base* parent = node->parent;
            detail::map::node_color lost = node->color;
            if (!node->has_left()) {
                child = node->right;
                node->replace_with(child);
            } else if (!node->has_right()) {
                child = node->left;
                node->replace_with(child);
            } else {
                // `following` is the first node under `node->right`, so
                // nothing is to its left. It takes `node`'s place and color,
                // which leaves the gap where it was.
                child = following->right;
                lost = following->color;
                if (following == node->right) {
                    parent = following;
                } else {
                    parent = following->parent;
                    following->replace_with(child);
                    following->right = node->right;
                    following->right->parent = following;
                }
                node->replace_with(following);
                following->left = node->left;
                following->left->parent = following;
                following->color = node->color;
            }

            *node = node_base();
            --this->count_;
            if (lost == detail::map::node_color::black) {
                parent->rebalance_erased(child);
            }
            return following;
        }

        // Forgets all nodes without freeing them.
        constexpr void forget_nodes() noexcept {
            this->sentinel = node_base();
            this->first_node = &this->sentinel;
            this->count_ = 0;
        }

        // Exchanges all nodes with `other`, but not the comparators or
        // allocators. The two sentinels stay where they are, so the roots are
        // linked to their new one.
        constexpr void swap_nodes(map& other) noexcept {
            using std::swap;
            swap(this->sentinel, other.sentinel);
            swap(this->first_node, other.first_node);
            swap(this->count_, other.count_);
            this->adopt_root();
            other.adopt_root();
        }

        // Links the root, if there is one, back to this map's sentinel.
        constexpr void adopt_root() noexcept {
            if (this->sentinel.has_left()) {
                this->sentinel.left->parent = &this->sentinel;
            } else {
                this->first_node = &this->sentinel;
            }
        }

        // The value is constructed on its own because the allocator must
        // construct elements, but not the nodes that hold them.
        template<typename... Args>
        [[nodiscard]]
        constexpr auto make_node(Args&&... args) -> map_node* {
            node_allocator_type node_alloc(this->alloc);
            const node_pointer p = node_alloc_traits::allocate(node_alloc, 1);
            map_node* const made = std::construct_at(
                std::to_address(p),
                detail::map::deferred_value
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

        constexpr void free_node(node_base* const node) noexcept {
            node_type::free_node(this->alloc, static_cast<map_node*>(node));
        }

        // Moves the node out of `handle` and into the slot found for it,
        // unless the slot is taken.
        constexpr auto insert_node_at(
            const slot where,
            node_type& handle
        ) noexcept -> std::pair<iterator, bool> {
            if (*where.link != nullptr) {
                return {iterator(*where.link), false};
            }

            node_base* const node = handle.release();
            this->attach(where, node);
            return {iterator(node), true};
        }

        // Makes an element from `args`, and inserts it unless its key is
        // already here. If `args` hold the key, a duplicate isn't made at all.
        // `hint` may be null.
        template<typename... Args>
        constexpr auto emplace_at(
            node_base* const hint,
            Args&&... args
        ) -> std::pair<iterator, bool> {
            if constexpr (
                detail::map::holds_key<Key, std::remove_cvref_t<Args>...>
            ) {
                const slot where = this->find_slot(hint, held_key(args...));
                if (*where.link != nullptr) {
                    return {iterator(*where.link), false};
                }

                node_base* const made =
                    this->make_node(std::forward<Args>(args)...);
                this->attach(where, made);
                return {iterator(made), true};
            } else {
                node_type made(
                    this->make_node(std::forward<Args>(args)...),
                    this->alloc
                );
                return this->insert_node_at(
                    this->find_slot(
                        hint,
                        std::as_const(made.node_->value.first)
                    ),
                    made
                );
            }
        }

        // Makes an element from `key` and, for its mapped value, `args`,
        // unless the key is already here. `hint` may be null.
        template<typename K, typename... Args>
        constexpr auto try_emplace_at(
            node_base* const hint,
            K&& key,
            Args&&... args
        ) -> std::pair<iterator, bool> {
            const slot where = this->find_slot(hint, std::as_const(key));
            if (*where.link != nullptr) {
                return {iterator(*where.link), false};
            }

            node_base* const made = this->make_node(
                std::piecewise_construct,
                std::forward_as_tuple(std::forward<K>(key)),
                std::forward_as_tuple(std::forward<Args>(args)...)
            );
            this->attach(where, made);
            return {iterator(made), true};
        }

        // Makes an element from `key` and `value`, or assigns `value` to the
        // one whose key is already here. `hint` may be null.
        template<typename K, typename M>
        constexpr auto insert_or_assign_at(
            node_base* const hint,
            K&& key,
            M&& value
        ) -> std::pair<iterator, bool> {
            static_assert(
                std::is_assignable_v<mapped_type&, M&&>,
                "containers::map: the value must be assignable to mapped_type"
            );

            const slot where = this->find_slot(hint, std::as_const(key));
            if (*where.link != nullptr) {
                value_of(*where.link).second = std::forward<M>(value);
                return {iterator(*where.link), false};
            }

            node_base* const made = this->make_node(
                std::forward<K>(key),
                std::forward<M>(value)
            );
            this->attach(where, made);
            return {iterator(made), true};
        }

        // Inserts the elements of `[first, last)`. Trying the end first makes
        // this take linear time if they are sorted and come after every
        // element already here.
        template<typename It, typename Sent>
        constexpr void insert_from(It first, const Sent last) {
            for (; first != last; ++first) {
                this->emplace_at(&this->sentinel, *first);
            }
        }

        // Fills this map, which must be empty, with copies of `other`'s
        // elements. If `other` is an rvalue, its mapped values are moved, but
        // its keys are still copied, as they are const. The copy has the same
        // shape and colors, so it needs no rebalancing.
        template<typename Other>
        constexpr void clone_nodes(Other&& other) {
            const auto clone = [&](node_base* const node) -> node_base* {
                node_base* made;
                if constexpr (std::is_lvalue_reference_v<Other>) {
                    made = this->make_node(std::as_const(value_of(node)));
                } else {
                    made = this->make_node(std::move(value_of(node)));
                }
                made->color = node->color;
                return made;
            };

            if (other.empty()) {
                return;
            }

            node_base* from = other.sentinel.left;
            node_base* to = clone(from);
            this->link({&this->sentinel, &this->sentinel.left}, to);

            // Walk both trees together, making each node the first time it is
            // reached. Both walks are back at the root when they are done.
            while (from != &other.sentinel) {
                if (from->has_left() && !to->has_left()) {
                    from = from->left;
                    node_base* const made = clone(from);
                    this->link({to, &to->left}, made);
                    to = made;
                } else if (from->has_right() && !to->has_right()) {
                    from = from->right;
                    node_base* const made = clone(from);
                    this->link({to, &to->right}, made);
                    to = made;
                } else {
                    from = from->parent;
                    to = to->parent;
                }
            }
        }

        // The first node that is not before `key`.
        template<typename K>
        [[nodiscard]]
        constexpr auto lower_node(const K& key) const -> node_base* {
            node_base* result = this->end_node();
            node_base* node = this->sentinel.left;
            while (node != nullptr) {
                if (this->precedes(key_of(node), key)) {
                    node = node->right;
                } else {
                    result = node;
                    node = node->left;
                }
            }
            return result;
        }

        // The first node that is after `key`.
        template<typename K>
        [[nodiscard]]
        constexpr auto upper_node(const K& key) const -> node_base* {
            node_base* result = this->end_node();
            node_base* node = this->sentinel.left;
            while (node != nullptr) {
                if (this->precedes(key, key_of(node))) {
                    result = node;
                    node = node->left;
                } else {
                    node = node->right;
                }
            }
            return result;
        }

        template<typename K>
        [[nodiscard]]
        constexpr auto find_node(const K& key) const -> node_base* {
            node_base* const node = this->lower_node(key);
            if (
                node == this->end_node() ||
                this->precedes(key, key_of(node))
            ) {
                return this->end_node();
            }
            return node;
        }

        // The value mapped to `key`, which must be here.
        template<typename K>
        [[nodiscard]]
        constexpr auto mapped_at(const K& key) const -> mapped_type& {
            node_base* const node = this->find_node(key);
            if (node == this->end_node()) [[unlikely]] {
                throw std::out_of_range("containers::map::at: no such key");
            }
            return value_of(node).second;
        }

        // Removes the elements equivalent to `key`, and returns how many.
        template<typename K>
        constexpr auto erase_key(const K& key) -> size_type {
            const size_type old_count = this->count_;
            const const_iterator first(this->lower_node(key));
            const const_iterator last(this->upper_node(key));
            this->erase(first, last);
            return old_count - this->count_;
        }

        template<typename K>
        [[nodiscard]]
        constexpr auto extract_key(const K& key) -> node_type {
            node_base* const node = this->find_node(key);
            if (node == &this->sentinel) {
                return node_type();
            }
            return this->extract(const_iterator(node));
        }

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr map() noexcept(
            std::is_nothrow_default_constructible_v<key_compare> &&
            std::is_nothrow_copy_constructible_v<key_compare> &&
            std::is_nothrow_default_constructible_v<allocator_type>
        ) : map(key_compare()) {}

        constexpr explicit map(
            const key_compare& comp,
            const allocator_type& alloc = allocator_type()
        ) noexcept(
            std::is_nothrow_copy_constructible_v<key_compare>
        ) : comp(comp), alloc(alloc), first_node(&this->sentinel), count_(0) {}

        constexpr explicit map(const allocator_type& alloc)
            : map(key_compare(), alloc) {}

        template<std::input_iterator InputIt>
        constexpr map(
            InputIt first,
            InputIt last,
            const key_compare& comp = key_compare(),
            const allocator_type& alloc = allocator_type()
        ) : map(comp, alloc) {
            this->insert_from(std::move(first), std::move(last));
        }

        template<std::input_iterator InputIt>
        constexpr map(
            InputIt first,
            InputIt last,
            const allocator_type& alloc
        ) : map(
                std::move(first),
                std::move(last),
                key_compare(),
                alloc
            ) {}

        template<detail::map::container_compatible_range<value_type> R>
        constexpr map(
            std::from_range_t,
            R&& range,
            const key_compare& comp = key_compare(),
            const allocator_type& alloc = allocator_type()
        ) : map(comp, alloc) {
            this->insert_range(std::forward<R>(range));
        }

        template<detail::map::container_compatible_range<value_type> R>
        constexpr map(
            std::from_range_t,
            R&& range,
            const allocator_type& alloc
        ) : map(
                std::from_range,
                std::forward<R>(range),
                key_compare(),
                alloc
            ) {}

        constexpr map(
            const std::initializer_list<value_type> values,
            const key_compare& comp = key_compare(),
            const allocator_type& alloc = allocator_type()
        ) : map(comp, alloc) {
            this->insert_from(values.begin(), values.end());
        }

        constexpr map(
            const std::initializer_list<value_type> values,
            const allocator_type& alloc
        ) : map(values, key_compare(), alloc) {}

        constexpr map(const map& other)
            : map(
                other,
                alloc_traits::select_on_container_copy_construction(
                    other.alloc
                )
            ) {}

        constexpr map(
            const map& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : map(other.comp, alloc) {
            this->clone_nodes(other);
        }

        // Copies the comparator, so that `other` can still be used.
        constexpr map(map&& other) noexcept(
            std::is_nothrow_copy_constructible_v<key_compare>
        ) : comp(other.comp),
            alloc(std::move(other.alloc)),
            first_node(&this->sentinel),
            count_(0) {
            this->swap_nodes(other);
        }

        // Takes `other`'s nodes if `alloc` can free them, and otherwise moves
        // its elements one by one. Either way, `other` is left empty.
        constexpr map(
            map&& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : map(other.comp, alloc) {
            if constexpr (alloc_traits::is_always_equal::value) {
                this->swap_nodes(other);
            } else if (this->alloc == other.alloc) {
                this->swap_nodes(other);
            } else {
                // Moved-from elements may be out of order, so don't keep any.
                try {
                    this->clone_nodes(std::move(other));
                } catch (...) {
                    other.clear();
                    throw;
                }
                other.clear();
            }
        }

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~map() { this->clear(); }

        // ── Operators ───────────────────────────────────────────────────────
        // If copying an element throws, this map is unchanged.
        constexpr auto operator=(const map& other) -> map& {
            if (this == std::addressof(other)) {
                return *this;
            }

            constexpr bool propagate =
                alloc_traits::propagate_on_container_copy_assignment::value;

            map copy(
                other,
                propagate ? other.alloc : this->alloc
            );
            this->clear();
            this->comp = other.comp;
            if constexpr (propagate) {
                this->alloc = other.alloc;
            }
            this->swap_nodes(copy);
            return *this;
        }

        constexpr auto operator=(map&& other) noexcept(
            alloc_traits::is_always_equal::value &&
            std::is_nothrow_move_assignable_v<key_compare>
        ) -> map& {
            if (this == std::addressof(other)) {
                return *this;
            }

            if constexpr (
                alloc_traits::propagate_on_container_move_assignment::value
            ) {
                this->clear();
                this->alloc = std::move(other.alloc);
            } else if constexpr (!alloc_traits::is_always_equal::value) {
                if (this->alloc != other.alloc) {
                    // This allocator can't free `other`'s nodes, so move the
                    // elements one by one.
                    map moved(std::move(other), this->alloc);
                    this->clear();
                    this->comp = std::move(other.comp);
                    this->swap_nodes(moved);
                    return *this;
                }
            }

            this->clear();
            this->comp = std::move(other.comp);
            this->swap_nodes(other);
            return *this;
        }

        constexpr auto operator=(
            const std::initializer_list<value_type> values
        ) -> map& {
            this->clear();
            this->insert(values);
            return *this;
        }

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto get_allocator() const noexcept -> allocator_type {
            return this->alloc;
        }

        [[nodiscard]]
        constexpr auto key_comp() const -> key_compare { return this->comp; }

        [[nodiscard]]
        constexpr auto value_comp() const -> value_compare {
            return value_compare(this->comp);
        }

        // Iterators visit the elements in order of their keys.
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

        [[nodiscard]]
        constexpr auto empty() const noexcept -> bool {
            return this->count_ == 0;
        }

        [[nodiscard]]
        constexpr auto size() const noexcept -> size_type {
            return this->count_;
        }

        // The most elements the allocator could provide, and that iterator
        // differences can still count.
        [[nodiscard]]
        constexpr auto max_size() const noexcept -> size_type {
            return std::min<size_type>(
                node_alloc_traits::max_size(node_allocator_type(this->alloc)),
                static_cast<size_type>(
                    std::numeric_limits<difference_type>::max()
                ) / sizeof(map_node)
            );
        }

        // The value mapped to `key`. If the key isn't here, this inserts it
        // with a value-initialized one.
        constexpr auto operator[](const key_type& key) -> mapped_type& {
            return this->try_emplace_at(nullptr, key).first->second;
        }

        constexpr auto operator[](key_type&& key) -> mapped_type& {
            return this->try_emplace_at(nullptr, std::move(key)).first->second;
        }

        template<typename K>
        requires detail::map::transparent<Compare>
        constexpr auto operator[](K&& key) -> mapped_type& {
            return this->try_emplace_at(
                nullptr,
                std::forward<K>(key)
            ).first->second;
        }

        // The value mapped to `key`. Throws `std::out_of_range` if the key
        // isn't here.
        [[nodiscard]]
        constexpr auto at(const key_type& key) -> mapped_type& {
            return this->mapped_at(key);
        }

        [[nodiscard]]
        constexpr auto at(const key_type& key) const -> const mapped_type& {
            return this->mapped_at(key);
        }

        template<typename K>
        requires detail::map::transparent<Compare>
        [[nodiscard]]
        constexpr auto at(const K& key) -> mapped_type& {
            return this->mapped_at(key);
        }

        template<typename K>
        requires detail::map::transparent<Compare>
        [[nodiscard]]
        constexpr auto at(const K& key) const -> const mapped_type& {
            return this->mapped_at(key);
        }

        // Inserting does nothing if an equivalent key is already here. It
        // returns the element with that key, and whether it was inserted. If
        // inserting one element throws, the map is unchanged.
        template<typename... Args>
        constexpr auto emplace(Args&&... args) -> std::pair<iterator, bool> {
            return this->emplace_at(nullptr, std::forward<Args>(args)...);
        }

        // A hint is the position to try inserting before. It only affects
        // how long inserting takes.
        template<typename... Args>
        constexpr auto emplace_hint(
            const const_iterator hint,
            Args&&... args
        ) -> iterator {
            return this->emplace_at(
                hint.node_,
                std::forward<Args>(args)...
            ).first;
        }

        constexpr auto insert(
            const value_type& value
        ) -> std::pair<iterator, bool> {
            return this->emplace(value);
        }

        constexpr auto insert(
            value_type&& value
        ) -> std::pair<iterator, bool> {
            return this->emplace(std::move(value));
        }

        template<typename P>
        requires std::is_constructible_v<value_type, P&&>
        constexpr auto insert(P&& value) -> std::pair<iterator, bool> {
            return this->emplace(std::forward<P>(value));
        }

        constexpr auto insert(
            const const_iterator hint,
            const value_type& value
        ) -> iterator {
            return this->emplace_hint(hint, value);
        }

        constexpr auto insert(
            const const_iterator hint,
            value_type&& value
        ) -> iterator {
            return this->emplace_hint(hint, std::move(value));
        }

        template<typename P>
        requires std::is_constructible_v<value_type, P&&>
        constexpr auto insert(
            const const_iterator hint,
            P&& value
        ) -> iterator {
            return this->emplace_hint(hint, std::forward<P>(value));
        }

        template<std::input_iterator InputIt>
        constexpr void insert(InputIt first, InputIt last) {
            this->insert_from(std::move(first), std::move(last));
        }

        constexpr void insert(const std::initializer_list<value_type> values) {
            this->insert_from(values.begin(), values.end());
        }

        template<detail::map::container_compatible_range<value_type> R>
        constexpr void insert_range(R&& range) {
            this->insert_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        // Inserts `key` with a mapped value made from `args`. If the key is
        // already here, nothing is made or moved from.
        template<typename... Args>
        constexpr auto try_emplace(
            const key_type& key,
            Args&&... args
        ) -> std::pair<iterator, bool> {
            return this->try_emplace_at(
                nullptr,
                key,
                std::forward<Args>(args)...
            );
        }

        template<typename... Args>
        constexpr auto try_emplace(
            key_type&& key,
            Args&&... args
        ) -> std::pair<iterator, bool> {
            return this->try_emplace_at(
                nullptr,
                std::move(key),
                std::forward<Args>(args)...
            );
        }

        template<typename K, typename... Args>
        requires detail::map::transparent_key<
            K,
            Compare,
            iterator,
            const_iterator
        >
        constexpr auto try_emplace(
            K&& key,
            Args&&... args
        ) -> std::pair<iterator, bool> {
            return this->try_emplace_at(
                nullptr,
                std::forward<K>(key),
                std::forward<Args>(args)...
            );
        }

        template<typename... Args>
        constexpr auto try_emplace(
            const const_iterator hint,
            const key_type& key,
            Args&&... args
        ) -> iterator {
            return this->try_emplace_at(
                hint.node_,
                key,
                std::forward<Args>(args)...
            ).first;
        }

        template<typename... Args>
        constexpr auto try_emplace(
            const const_iterator hint,
            key_type&& key,
            Args&&... args
        ) -> iterator {
            return this->try_emplace_at(
                hint.node_,
                std::move(key),
                std::forward<Args>(args)...
            ).first;
        }

        template<typename K, typename... Args>
        requires detail::map::transparent<Compare>
        constexpr auto try_emplace(
            const const_iterator hint,
            K&& key,
            Args&&... args
        ) -> iterator {
            return this->try_emplace_at(
                hint.node_,
                std::forward<K>(key),
                std::forward<Args>(args)...
            ).first;
        }

        // Inserts `key` with `value`, or assigns `value` to the element whose
        // key is already here. The `bool` is whether it was inserted.
        template<typename M>
        constexpr auto insert_or_assign(
            const key_type& key,
            M&& value
        ) -> std::pair<iterator, bool> {
            return this->insert_or_assign_at(
                nullptr,
                key,
                std::forward<M>(value)
            );
        }

        template<typename M>
        constexpr auto insert_or_assign(
            key_type&& key,
            M&& value
        ) -> std::pair<iterator, bool> {
            return this->insert_or_assign_at(
                nullptr,
                std::move(key),
                std::forward<M>(value)
            );
        }

        template<typename K, typename M>
        requires detail::map::transparent<Compare>
        constexpr auto insert_or_assign(
            K&& key,
            M&& value
        ) -> std::pair<iterator, bool> {
            return this->insert_or_assign_at(
                nullptr,
                std::forward<K>(key),
                std::forward<M>(value)
            );
        }

        template<typename M>
        constexpr auto insert_or_assign(
            const const_iterator hint,
            const key_type& key,
            M&& value
        ) -> iterator {
            return this->insert_or_assign_at(
                hint.node_,
                key,
                std::forward<M>(value)
            ).first;
        }

        template<typename M>
        constexpr auto insert_or_assign(
            const const_iterator hint,
            key_type&& key,
            M&& value
        ) -> iterator {
            return this->insert_or_assign_at(
                hint.node_,
                std::move(key),
                std::forward<M>(value)
            ).first;
        }

        template<typename K, typename M>
        requires detail::map::transparent<Compare>
        constexpr auto insert_or_assign(
            const const_iterator hint,
            K&& key,
            M&& value
        ) -> iterator {
            return this->insert_or_assign_at(
                hint.node_,
                std::forward<K>(key),
                std::forward<M>(value)
            ).first;
        }

        // Inserts an extracted node, whose allocator must equal this map's.
        // If its key is already here, the node is handed back.
        constexpr auto insert(node_type&& node) -> insert_return_type {
            if (node.empty()) {
                return {this->end(), false, node_type()};
            }

            const auto [position, inserted] = this->insert_node_at(
                this->find_slot(std::as_const(node.key())),
                node
            );
            return {position, inserted, std::move(node)};
        }

        // Leaves the node in `node` if its key is already here.
        constexpr auto insert(
            const const_iterator hint,
            node_type&& node
        ) -> iterator {
            if (node.empty()) {
                return this->end();
            }

            return this->insert_node_at(
                this->find_slot(hint.node_, std::as_const(node.key())),
                node
            ).first;
        }

        // Takes the element at `position`, which must exist, out of the map
        // without copying or moving it.
        [[nodiscard]]
        constexpr auto extract(const const_iterator position) -> node_type {
            this->detach(position.node_);
            return node_type(
                static_cast<map_node*>(position.node_),
                this->alloc
            );
        }

        // Returns an empty node if `key` isn't here.
        [[nodiscard]]
        constexpr auto extract(const key_type& key) -> node_type {
            return this->extract_key(key);
        }

        template<typename K>
        requires detail::map::transparent_key<
            K,
            Compare,
            iterator,
            const_iterator
        >
        [[nodiscard]]
        constexpr auto extract(K&& key) -> node_type {
            return this->extract_key(key);
        }

        // Moves the nodes of `source` whose keys aren't here into this map.
        // The two maps' allocators must be equal.
        template<typename OtherCompare>
        constexpr void merge(map<Key, T, OtherCompare, Allocator>& source) {
            node_base* node = source.first_node;
            while (node != &source.sentinel) {
                const slot where = this->find_slot(
                    &this->sentinel,
                    key_of(node)
                );
                if (*where.link == nullptr) {
                    node_base* const moved = node;
                    node = source.detach(moved);
                    this->attach(where, moved);
                } else {
                    node = node->next();
                }
            }
        }

        template<typename OtherCompare>
        constexpr void merge(map<Key, T, OtherCompare, Allocator>&& source) {
            this->merge(source);
        }

        // Removes the element at `position`, which must exist, and returns
        // the one after it.
        constexpr auto erase(const iterator position) noexcept -> iterator {
            return this->erase(const_iterator(position));
        }

        constexpr auto erase(
            const const_iterator position
        ) noexcept -> iterator {
            node_base* const following = this->detach(position.node_);
            this->free_node(position.node_);
            return iterator(following);
        }

        // Removes the elements of `[first, last)`, and returns `last`.
        constexpr auto erase(
            const_iterator first,
            const const_iterator last
        ) noexcept -> iterator {
            if (first == this->cbegin() && last == this->cend()) {
                this->clear();
                return this->end();
            }

            while (first != last) {
                first = this->erase(first);
            }
            return iterator(last.node_);
        }

        // Removes the element equivalent to `key`, and returns how many were
        // removed.
        constexpr auto erase(const key_type& key) -> size_type {
            return this->erase_key(key);
        }

        // A transparent comparator may find several elements equivalent to
        // `key`. This removes them all.
        template<typename K>
        requires detail::map::transparent_key<
            K,
            Compare,
            iterator,
            const_iterator
        >
        constexpr auto erase(K&& key) -> size_type {
            return this->erase_key(key);
        }

        constexpr void swap(map& other) noexcept(
            alloc_traits::is_always_equal::value &&
            std::is_nothrow_swappable_v<key_compare>
        ) {
            using std::swap;
            swap(this->comp, other.comp);
            if constexpr (alloc_traits::propagate_on_container_swap::value) {
                swap(this->alloc, other.alloc);
            }
            this->swap_nodes(other);
        }

        constexpr void clear() noexcept {
            node_base* node = this->sentinel.left;
            this->forget_nodes();
            while (node != nullptr) {
                if (node->has_left()) {
                    // Rotate the left child up, so that in the end every node
                    // has only a right child, and is freed in order.
                    node_base* const left = node->left;
                    node->left = left->right;
                    left->right = node;
                    node = left;
                } else {
                    this->free_node(std::exchange(node, node->right));
                }
            }
        }

        // Each of these lookups also takes anything the comparator can
        // compare with a key, if the comparator is transparent.
        [[nodiscard]]
        constexpr auto find(const key_type& key) -> iterator {
            return iterator(this->find_node(key));
        }

        [[nodiscard]]
        constexpr auto find(const key_type& key) const -> const_iterator {
            return const_iterator(this->find_node(key));
        }

        template<typename K>
        requires detail::map::transparent<Compare>
        [[nodiscard]]
        constexpr auto find(const K& key) -> iterator {
            return iterator(this->find_node(key));
        }

        template<typename K>
        requires detail::map::transparent<Compare>
        [[nodiscard]]
        constexpr auto find(const K& key) const -> const_iterator {
            return const_iterator(this->find_node(key));
        }

        [[nodiscard]]
        constexpr auto count(const key_type& key) const -> size_type {
            return this->contains(key) ? 1 : 0;
        }

        template<typename K>
        requires detail::map::transparent<Compare>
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
        requires detail::map::transparent<Compare>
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
        requires detail::map::transparent<Compare>
        [[nodiscard]]
        constexpr auto lower_bound(const K& key) -> iterator {
            return iterator(this->lower_node(key));
        }

        template<typename K>
        requires detail::map::transparent<Compare>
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
        requires detail::map::transparent<Compare>
        [[nodiscard]]
        constexpr auto upper_bound(const K& key) -> iterator {
            return iterator(this->upper_node(key));
        }

        template<typename K>
        requires detail::map::transparent<Compare>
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
        requires detail::map::transparent<Compare>
        [[nodiscard]]
        constexpr auto equal_range(
            const K& key
        ) -> std::pair<iterator, iterator> {
            return {this->lower_bound(key), this->upper_bound(key)};
        }

        template<typename K>
        requires detail::map::transparent<Compare>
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
        typename Compare = std::less<detail::map::iter_key_t<InputIt>>,
        detail::map::allocator_like Alloc =
            std::allocator<detail::map::iter_element_t<InputIt>>
    >
    requires (!detail::map::allocator_like<Compare>)
    map(InputIt, InputIt, Compare = Compare(), Alloc = Alloc())
        -> map<
            detail::map::iter_key_t<InputIt>,
            detail::map::iter_mapped_t<InputIt>,
            Compare,
            Alloc
        >;

    template<std::input_iterator InputIt, detail::map::allocator_like Alloc>
    map(InputIt, InputIt, Alloc)
        -> map<
            detail::map::iter_key_t<InputIt>,
            detail::map::iter_mapped_t<InputIt>,
            std::less<detail::map::iter_key_t<InputIt>>,
            Alloc
        >;

    template<
        std::ranges::input_range R,
        typename Compare = std::less<detail::map::range_key_t<R>>,
        detail::map::allocator_like Alloc =
            std::allocator<detail::map::range_element_t<R>>
    >
    requires (!detail::map::allocator_like<Compare>)
    map(std::from_range_t, R&&, Compare = Compare(), Alloc = Alloc())
        -> map<
            detail::map::range_key_t<R>,
            detail::map::range_mapped_t<R>,
            Compare,
            Alloc
        >;

    template<std::ranges::input_range R, detail::map::allocator_like Alloc>
    map(std::from_range_t, R&&, Alloc)
        -> map<
            detail::map::range_key_t<R>,
            detail::map::range_mapped_t<R>,
            std::less<detail::map::range_key_t<R>>,
            Alloc
        >;

    template<
        typename Key,
        typename T,
        typename Compare = std::less<Key>,
        detail::map::allocator_like Alloc =
            std::allocator<std::pair<const Key, T>>
    >
    requires (!detail::map::allocator_like<Compare>)
    map(
        std::initializer_list<std::pair<Key, T>>,
        Compare = Compare(),
        Alloc = Alloc()
    ) -> map<Key, T, Compare, Alloc>;

    template<typename Key, typename T, detail::map::allocator_like Alloc>
    map(std::initializer_list<std::pair<Key, T>>, Alloc)
        -> map<Key, T, std::less<Key>, Alloc>;

    // ── Operators ───────────────────────────────────────────────────────────
    // Maps are compared by their elements, both the keys and the values mapped
    // to them.
    template<
        typename Key,
        typename T,
        typename Compare,
        typename Allocator
    >
    requires std::equality_comparable<Key> && std::equality_comparable<T>
    [[nodiscard]]
    constexpr auto operator==(
        const map<Key, T, Compare, Allocator>& lhs,
        const map<Key, T, Compare, Allocator>& rhs
    ) -> bool {
        return lhs.size() == rhs.size() &&
            std::equal(lhs.begin(), lhs.end(), rhs.begin());
    }

    // Compares element by element. Elements are ordered with `<=>` when they
    // have it, and otherwise with `<`, not with the maps' comparator.
    template<
        typename Key,
        typename T,
        typename Compare,
        typename Allocator
    >
    requires requires(const Key& key, const T& value) {
        { key < key } -> std::convertible_to<bool>;
        { value < value } -> std::convertible_to<bool>;
    }
    [[nodiscard]]
    constexpr auto operator<=>(
        const map<Key, T, Compare, Allocator>& lhs,
        const map<Key, T, Compare, Allocator>& rhs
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
    template<
        typename Key,
        typename T,
        typename Compare,
        typename Allocator
    >
    constexpr void swap(
        map<Key, T, Compare, Allocator>& lhs,
        map<Key, T, Compare, Allocator>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }

    // Removes every element for which `pred` is true, and returns how many.
    template<
        typename Key,
        typename T,
        typename Compare,
        typename Allocator,
        typename Predicate
    >
    constexpr auto erase_if(
        map<Key, T, Compare, Allocator>& container,
        Predicate pred
    ) -> typename map<Key, T, Compare, Allocator>::size_type {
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

namespace containers::pmr {
    // ── Type Aliases ────────────────────────────────────────────────────────
    template<typename Key, typename T, typename Compare = std::less<Key>>
    using map = containers::map<
        Key,
        T,
        Compare,
        std::pmr::polymorphic_allocator<std::pair<const Key, T>>
    >;
} // namespace containers::pmr

#endif // #ifndef CONTAINERS_MAP_HPP
