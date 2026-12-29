#ifndef CONTAINERS_B_TREE_HPP
#define CONTAINERS_B_TREE_HPP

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
#include "containers/detail/b_tree/branch_node.hpp"
#include "containers/detail/b_tree/concepts.hpp"
#include "containers/detail/b_tree/const_iterator.hpp"
#include "containers/detail/b_tree/insert_return.hpp"
#include "containers/detail/b_tree/node.hpp"
#include "containers/detail/b_tree/node_handle.hpp"
#include "containers/detail/b_tree/position.hpp"
#include "containers/detail/synth_three_way_fn.hpp"

namespace containers {
    // ── `class b_tree` Definition ───────────────────────────────────────────
    // A sorted container of unique keys, with the same interface as
    // `std::set<Key, Compare, Allocator>`.
    //
    // Each node holds many elements, and a node that isn't a leaf has a child
    // between every two of them and at both ends. Every node but the root
    // stays about half full or more, and all leaves are at the same depth, so
    // finding, inserting and erasing all take logarithmic time, and visit far
    // fewer nodes than in a binary tree.
    //
    // Keeping elements side by side makes some of `std::set`'s guarantees
    // impossible:
    //
    // - Inserting, erasing, extracting and merging move other elements, so
    //   they invalidate all iterators (`end()` too), pointers and references
    //   to the trees they change. Use the iterator that they return instead.
    //   Swapping and moving whole trees keep them valid, as in `std::set`.
    // - `Key` must have a move constructor that is `noexcept`.
    // - Extracting an element moves it into the node handle, and inserting
    //   the handle moves it again.
    // - Erasing at an iterator may take logarithmic time, where `std::set`
    //   takes constant time on average.
    template<
        typename Key,
        typename Compare = std::less<Key>,
        typename Allocator = std::allocator<Key>
    >
    class b_tree {
        static_assert(
            std::is_same_v<typename Allocator::value_type, Key>,
            "containers::b_tree: Allocator::value_type must be Key"
        );

        static_assert(
            std::is_nothrow_move_constructible_v<Key>,
            "containers::b_tree: Key's move constructor must be noexcept"
        );

    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using key_type = Key;

        using key_compare = Compare;

        using value_type = Key;

        using value_compare = Compare;

        using allocator_type = Allocator;

        using size_type = std::size_t;

        using difference_type = std::ptrdiff_t;

        using reference = value_type&;

        using const_reference = const value_type&;

        using pointer = std::allocator_traits<allocator_type>::pointer;

        using const_pointer =
            std::allocator_traits<allocator_type>::const_pointer;

        using const_iterator =
            detail::b_tree::const_iterator<Key, Allocator>;

        // Elements can't be changed in place, so both are the same type.
        using iterator = const_iterator;

        using reverse_iterator = std::reverse_iterator<iterator>;

        using const_reverse_iterator = std::reverse_iterator<const_iterator>;

        using node_type =
            detail::b_tree::node_handle<Key, Allocator>;

        using insert_return_type =
            detail::b_tree::insert_return<iterator, node_type>;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using alloc_traits = std::allocator_traits<allocator_type>;

        // A leaf, or the part of a branch that a leaf has too.
        using node = detail::b_tree::node<value_type>;

        using branch_node = detail::b_tree::branch_node<value_type>;

        using position = detail::b_tree::position<value_type>;

        // ── `struct boundary` Definition ────────────────────────────────────
        // A place between two elements.
        struct boundary {
            // ── Fields ──────────────────────────────────────────────────────
            // The place in a leaf, which may be the leaf's end.
            position where;

            // The element after it, or the end of the tree.
            position following;
        };

        // ── `struct vacancy` Definition ─────────────────────────────────────
        // The place in a leaf where a key belongs. If `is_taken`, it is that
        // of the equivalent key that is already in the tree.
        struct vacancy {
            // ── Fields ──────────────────────────────────────────────────────
            position where;

            bool is_taken;
        };

        // ── Friends ─────────────────────────────────────────────────────────
        // `merge` takes elements from trees with other comparators.
        template<typename, typename, typename>
        friend class b_tree;

        // ── Fields ──────────────────────────────────────────────────────────
        [[no_unique_address]]
        key_compare comp;

        [[no_unique_address]]
        allocator_type alloc;

        // These are all null if the tree is empty.
        node* root = nullptr;

        node* first_leaf = nullptr;

        node* last_leaf = nullptr;

        size_type count_ = 0;

        // ── Static Methods (Private) ────────────────────────────────────────
        // The first index in `within` whose element `pred` is false for, or
        // its count if there is none. `pred` must be true for every element
        // before that one, and false for every element after it.
        template<typename Predicate>
        [[nodiscard]]
        static constexpr auto partition_index(
            node* const within,
            Predicate pred
        ) -> std::size_t {
            std::size_t first = 0;
            std::size_t last = within->count;
            while (first != last) {
                const std::size_t middle = first + (last - first) / 2;
                if (pred(std::as_const(within->value(middle)))) {
                    first = middle + 1;
                } else {
                    last = middle;
                }
            }
            return first;
        }

        // Whether a node would still hold enough with one element less.
        [[nodiscard]]
        static constexpr auto can_spare(
            const node* const neighbor
        ) noexcept -> bool {
            return neighbor->count > node::least_count;
        }

        // ── Methods (Private) ───────────────────────────────────────────────
        // Whether `lhs` is ordered before `rhs`.
        template<typename T, typename U>
        [[nodiscard]]
        constexpr auto precedes(const T& lhs, const U& rhs) const -> bool {
            return static_cast<bool>(this->comp(lhs, rhs));
        }

        [[nodiscard]]
        constexpr auto first_position() const noexcept -> position {
            return {this->first_leaf, 0};
        }

        [[nodiscard]]
        constexpr auto end_position() const noexcept -> position {
            if (this->last_leaf == nullptr) {
                return {};
            }
            return {this->last_leaf, this->last_leaf->count};
        }

        // The boundary after the last element for which `pred` is true, from
        // the root down. `pred` must be true for every element before that
        // one, and false for every element after it.
        template<typename Predicate>
        [[nodiscard]]
        constexpr auto partition(Predicate pred) const -> boundary {
            boundary found{{}, this->end_position()};
            node* current = this->root;
            while (current != nullptr) {
                const position where{current, partition_index(current, pred)};
                if (where.has_value()) {
                    found.following = where;
                }

                if (current->is_leaf) {
                    found.where = where;
                    break;
                }
                current = as_branch(current)->child(where.index);
            }
            return found;
        }

        // Finds where `key` belongs, from the root down.
        template<typename K>
        [[nodiscard]]
        constexpr auto find_vacancy(const K& key) const -> vacancy {
            const boundary found = this->partition(
                [&](const value_type& value) {
                    return this->precedes(value, key);
                }
            );

            if (
                found.following.has_value() &&
                !this->precedes(key, std::as_const(found.following.value()))
            ) {
                return {found.following, true};
            }
            return {found.where, false};
        }

        // Finds where `key` belongs, trying just before `hint` first.
        template<typename K>
        [[nodiscard]]
        constexpr auto find_vacancy(
            const position hint,
            const K& key
        ) const -> vacancy {
            if (
                !hint.has_value() ||
                this->precedes(key, std::as_const(hint.value()))
            ) {
                if (hint == this->first_position()) {
                    return {hint, false};
                }

                // Of two elements side by side, at least one is in a leaf.
                const position previous = hint.previous();
                if (this->precedes(std::as_const(previous.value()), key)) {
                    if (previous.node->is_leaf) {
                        return {{previous.node, previous.index + 1}, false};
                    }
                    return {hint, false};
                }
            }
            return this->find_vacancy(key);
        }

        // Makes a `node` or `branch_node` with nothing in it.
        template<typename Node>
        [[nodiscard]]
        constexpr auto allocate_node() -> Node* {
            using node_allocator_type =
                alloc_traits::template rebind_alloc<Node>;
            using node_alloc_traits =
                std::allocator_traits<node_allocator_type>;

            node_allocator_type node_alloc(this->alloc);
            return std::construct_at(
                std::to_address(node_alloc_traits::allocate(node_alloc, 1))
            );
        }

        template<typename Node>
        constexpr void deallocate_node(Node* const old) noexcept {
            using node_allocator_type =
                alloc_traits::template rebind_alloc<Node>;
            using node_alloc_traits =
                std::allocator_traits<node_allocator_type>;
            using node_pointer = node_alloc_traits::pointer;

            node_allocator_type node_alloc(this->alloc);
            const node_pointer p =
                std::pointer_traits<node_pointer>::pointer_to(*old);
            std::destroy_at(old);
            node_alloc_traits::deallocate(node_alloc, p, 1);
        }

        [[nodiscard]]
        constexpr auto make_node(const bool is_leaf) -> node* {
            if (is_leaf) {
                return this->template allocate_node<node>();
            }
            return this->template allocate_node<branch_node>();
        }

        // Frees a node, but not its elements or children.
        constexpr void free_node(node* const old) noexcept {
            if (old->is_leaf) {
                this->deallocate_node(old);
            } else {
                this->deallocate_node(as_branch(old));
            }
        }

        // Frees a node with all of the elements and nodes under it.
        constexpr void free_subtree(node* const top) noexcept {
            if (!top->is_leaf) {
                for (std::size_t i = 0; i <= top->count; ++i) {
                    // A copy that wasn't finished may be missing a child.
                    if (node* const child = as_branch(top)->child(i)) {
                        this->free_subtree(child);
                    }
                }
            }
            for (std::size_t i = 0; i < top->count; ++i) {
                this->destroy_value({top, i});
            }
            this->free_node(top);
        }

        // Constructs an element in an empty slot. This and the next four
        // leave the nodes' counts for the caller to correct.
        template<typename... Args>
        constexpr void construct_value(const position where, Args&&... args) {
            alloc_traits::construct(
                this->alloc,
                std::addressof(where.value()),
                std::forward<Args>(args)...
            );
        }

        constexpr void destroy_value(const position where) noexcept {
            alloc_traits::destroy(this->alloc, std::addressof(where.value()));
        }

        // Moves an element from one slot to another, which must be empty.
        constexpr void relocate(
            const position from,
            const position to
        ) noexcept {
            this->construct_value(to, std::move(from.value()));
            this->destroy_value(from);
        }

        // Moves the elements from `where` on one slot up, which leaves the
        // slot at `where` empty.
        constexpr void open_gap(const position where) noexcept {
            for (std::size_t i = where.node->count; i > where.index; --i) {
                this->relocate({where.node, i - 1}, {where.node, i});
            }
        }

        // Moves the elements after `where`, whose slot must be empty, one
        // slot down.
        constexpr void close_gap(const position where) noexcept {
            for (std::size_t i = where.index + 1; i < where.node->count; ++i) {
                this->relocate({where.node, i}, {where.node, i - 1});
            }
        }

        // Splits a full node in two around its middle element, which moves
        // to the branch above. That may split the branches above it as well.
        // Returns the new node, which comes after the old one.
        //
        // Every node is allocated before any element moves, so if allocating
        // throws, the tree is unchanged.
        constexpr auto split(node* const full) -> node* {
            node* const added = this->make_node(full->is_leaf);
            try {
                if (!full->has_parent()) {
                    branch_node* const new_root =
                        this->template allocate_node<branch_node>();
                    new_root->set_child(0, full);
                    this->root = new_root;
                } else if (full->parent->is_full()) {
                    this->split(full->parent);
                }
            } catch (...) {
                this->free_node(added);
                throw;
            }

            constexpr std::size_t kept = node::capacity / 2;
            constexpr std::size_t moved = node::capacity - kept - 1;
            for (std::size_t i = 0; i < moved; ++i) {
                this->relocate({full, kept + 1 + i}, {added, i});
            }
            if (!full->is_leaf) {
                for (std::size_t i = 0; i <= moved; ++i) {
                    as_branch(added)->set_child(
                        i,
                        as_branch(full)->child(kept + 1 + i)
                    );
                }
            }

            branch_node* const parent = full->parent;
            const std::size_t index = parent->index_of(full);
            this->open_gap({parent, index});
            this->relocate({full, kept}, {parent, index});
            parent->insert_child(index + 1, added);
            ++parent->count;

            full->count = kept;
            added->count = moved;
            if (full == this->last_leaf) {
                this->last_leaf = added;
            }
            return added;
        }

        // Makes sure that there is room to insert at `where`, and returns
        // the position to use instead, which may be in a new leaf.
        [[nodiscard]]
        constexpr auto make_room(const position where) -> position {
            node* const leaf = where.node;
            if (leaf == nullptr) {
                this->root = this->make_node(true);
                this->first_leaf = this->root;
                this->last_leaf = this->root;
                return this->first_position();
            }

            if (!leaf->is_full()) {
                return where;
            }

            node* const added = this->split(leaf);
            if (where.index <= leaf->count) {
                return where;
            }
            return {added, where.index - leaf->count - 1};
        }

        // Moves an element into its place in the tree, which must be in a
        // leaf. If allocating throws, neither the tree nor `value` is changed.
        constexpr auto attach(
            const position where,
            value_type& value
        ) -> position {
            const position made = this->make_room(where);
            this->open_gap(made);
            this->construct_value(made, std::move(value));
            ++made.node->count;
            ++this->count_;
            return made;
        }

        // Destroys the element at `where`, which must exist, and returns the
        // position of the element after it.
        constexpr auto detach(const position where) noexcept -> position {
            this->destroy_value(where);

            // Only leaves can lose an element without losing a child, so the
            // element before one in a branch takes its place.
            const bool was_in_leaf = where.node->is_leaf;
            const position gap = was_in_leaf ? where : where.previous();
            if (!was_in_leaf) {
                this->relocate(gap, where);
            }
            this->close_gap(gap);
            --gap.node->count;
            --this->count_;

            const position following = this->refill(gap).normalized();
            return was_in_leaf ? following : following.next();
        }

        // Makes sure that the node of `where`, which may have just lost an
        // element, holds enough. If not, it gets one from the node beside it
        // by way of the branch above, or the two are merged if neither
        // neighbor has one to spare. That may leave the branch above short.
        //
        // If the node is a leaf, returns where the place at `where` is now.
        constexpr auto refill(const position where) noexcept -> position {
            node* const current = where.node;
            if (!current->has_parent()) {
                return this->refill_root(where);
            }
            if (current->count >= node::least_count) {
                return where;
            }

            branch_node* const parent = current->parent;
            const std::size_t index = parent->index_of(current);
            const bool has_left = index > 0;
            if (has_left && can_spare(parent->child(index - 1))) {
                this->rotate_right({parent, index - 1});
                return {current, where.index + 1};
            }
            if (
                index < parent->count && can_spare(parent->child(index + 1))
            ) {
                this->rotate_left({parent, index});
                return where;
            }

            position moved = where;
            if (has_left) {
                node* const left = parent->child(index - 1);
                moved = {left, left->count + 1 + where.index};
                this->merge_around({parent, index - 1});
            } else {
                this->merge_around({parent, index});
            }
            this->refill({parent, 0});
            return moved;
        }

        // The root may hold as little as one element. An empty one is
        // replaced by its only child, or leaves the tree empty.
        constexpr auto refill_root(const position where) noexcept -> position {
            node* const old_root = this->root;
            if (old_root->count > 0) {
                return where;
            }

            if (old_root->is_leaf) {
                this->forget_nodes();
            } else {
                this->root = as_branch(old_root)->child(0);
                this->root->parent = nullptr;
            }
            this->free_node(old_root);
            return {};
        }

        // These three change the children on either side of an element in a
        // branch. This one moves that element to the end of the left child,
        // and the first element of the right one to its place.
        constexpr void rotate_left(const position middle) noexcept {
            branch_node* const parent = as_branch(middle.node);
            node* const left = parent->child(middle.index);
            node* const right = parent->child(middle.index + 1);

            this->relocate(middle, {left, left->count});
            this->relocate({right, 0}, middle);
            this->close_gap({right, 0});
            if (!left->is_leaf) {
                as_branch(left)->set_child(
                    left->count + 1,
                    as_branch(right)->child(0)
                );
                as_branch(right)->erase_child(0);
            }
            ++left->count;
            --right->count;
        }

        // Moves the element to the start of the right child, and the last
        // element of the left one to its place.
        constexpr void rotate_right(const position middle) noexcept {
            branch_node* const parent = as_branch(middle.node);
            node* const left = parent->child(middle.index);
            node* const right = parent->child(middle.index + 1);

            this->open_gap({right, 0});
            this->relocate(middle, {right, 0});
            this->relocate({left, left->count - 1}, middle);
            if (!left->is_leaf) {
                as_branch(right)->insert_child(
                    0,
                    as_branch(left)->child(left->count)
                );
            }
            --left->count;
            ++right->count;
        }

        // Moves the element, and then everything in the right child, to the
        // end of the left one, and frees the right one.
        constexpr void merge_around(const position middle) noexcept {
            branch_node* const parent = as_branch(middle.node);
            node* const left = parent->child(middle.index);
            node* const right = parent->child(middle.index + 1);

            const std::size_t offset = left->count + 1;
            this->relocate(middle, {left, left->count});
            for (std::size_t i = 0; i < right->count; ++i) {
                this->relocate({right, i}, {left, offset + i});
            }
            if (!left->is_leaf) {
                for (std::size_t i = 0; i <= right->count; ++i) {
                    as_branch(left)->set_child(
                        offset + i,
                        as_branch(right)->child(i)
                    );
                }
            }
            left->count = offset + right->count;

            this->close_gap(middle);
            parent->erase_child(middle.index + 1);
            --parent->count;

            if (right == this->last_leaf) {
                this->last_leaf = left;
            }
            this->free_node(right);
        }

        // Forgets all nodes without freeing them.
        constexpr void forget_nodes() noexcept {
            this->root = nullptr;
            this->first_leaf = nullptr;
            this->last_leaf = nullptr;
            this->count_ = 0;
        }

        // Exchanges all nodes with `other`, but not the comparators or
        // allocators.
        constexpr void swap_nodes(b_tree& other) noexcept {
            using std::swap;
            swap(this->root, other.root);
            swap(this->first_leaf, other.first_leaf);
            swap(this->last_leaf, other.last_leaf);
            swap(this->count_, other.count_);
        }

        // Moves the element out of `handle` and into the place found for it,
        // unless the place is taken.
        constexpr auto insert_node_at(
            const vacancy found,
            node_type& handle
        ) -> std::pair<iterator, bool> {
            if (found.is_taken) {
                return {iterator(found.where), false};
            }

            const position made = this->attach(found.where, handle.value());
            handle.reset();
            return {iterator(made), true};
        }

        // Makes an element from `key` in the place found for it, unless the
        // place is taken. The element is made before any others move, in case
        // making it throws, or `key` refers to part of one of them.
        template<typename K>
        constexpr auto insert_at(
            const vacancy found,
            K&& key
        ) -> std::pair<iterator, bool> {
            if (found.is_taken) {
                return {iterator(found.where), false};
            }

            node_type made(
                this->alloc,
                std::in_place,
                std::forward<K>(key)
            );
            return this->insert_node_at(found, made);
        }

        // Inserts the elements of `[first, last)`. Trying the end first makes
        // this take linear time if they are sorted and come after every
        // element already here.
        template<typename It, typename Sent>
        constexpr void insert_from(It first, const Sent last) {
            for (; first != last; ++first) {
                if constexpr (
                    std::is_same_v<
                        std::remove_cvref_t<std::iter_reference_t<It>>,
                        value_type
                    >
                ) {
                    // No element is made if the key is already here.
                    auto&& key = *first;
                    this->insert_at(
                        this->find_vacancy(this->end_position(), key),
                        std::forward<decltype(key)>(key)
                    );
                } else {
                    this->emplace_hint(this->cend(), *first);
                }
            }
        }

        // Fills this tree, which must be empty, with copies of `other`'s
        // elements, or with the elements themselves if `other` is an rvalue.
        // The copy has the same shape, so it needs no comparisons.
        template<typename Other>
        constexpr void clone_nodes(Other&& other) {
            if (other.empty()) {
                return;
            }

            this->root = this->template clone_subtree<
                std::is_lvalue_reference_v<Other>
            >(other.root);
            this->count_ = other.count_;

            this->first_leaf = this->root;
            while (!this->first_leaf->is_leaf) {
                this->first_leaf = as_branch(this->first_leaf)->child(0);
            }
            this->last_leaf = this->root;
            while (!this->last_leaf->is_leaf) {
                this->last_leaf = as_branch(this->last_leaf)->child(
                    this->last_leaf->count
                );
            }
        }

        // Makes a copy of the subtree under `from`, which holds copies of its
        // elements if `Copy`, and otherwise the elements themselves.
        template<bool Copy>
        [[nodiscard]]
        constexpr auto clone_subtree(node* const from) -> node* {
            node* const made = this->make_node(from->is_leaf);
            try {
                this->template clone_child<Copy>(from, made, 0);
                while (made->count < from->count) {
                    const position where{made, made->count};
                    value_type& value = from->value(made->count);
                    if constexpr (Copy) {
                        this->construct_value(where, std::as_const(value));
                    } else {
                        this->construct_value(where, std::move(value));
                    }
                    ++made->count;
                    this->template clone_child<Copy>(from, made, made->count);
                }
            } catch (...) {
                this->free_subtree(made);
                throw;
            }
            return made;
        }

        // Copies one of the children of `from`, if it has any, to `to`.
        template<bool Copy>
        constexpr void clone_child(
            node* const from,
            node* const to,
            const std::size_t index
        ) {
            if (from->is_leaf) {
                return;
            }

            // If copying throws, this shows that the child is missing.
            as_branch(to)->children[index] = nullptr;
            as_branch(to)->set_child(
                index,
                this->template clone_subtree<Copy>(
                    as_branch(from)->child(index)
                )
            );
        }

        // The first position whose element is not before `key`.
        template<typename K>
        [[nodiscard]]
        constexpr auto lower_position(const K& key) const -> position {
            return this->partition(
                [&](const value_type& value) {
                    return this->precedes(value, key);
                }
            ).following;
        }

        // The first position whose element is after `key`.
        template<typename K>
        [[nodiscard]]
        constexpr auto upper_position(const K& key) const -> position {
            return this->partition(
                [&](const value_type& value) {
                    return !this->precedes(key, value);
                }
            ).following;
        }

        template<typename K>
        [[nodiscard]]
        constexpr auto find_position(const K& key) const -> position {
            const vacancy found = this->find_vacancy(key);
            return found.is_taken ? found.where : this->end_position();
        }

        // Removes the elements equivalent to `key`, and returns how many.
        template<typename K>
        constexpr auto erase_key(const K& key) -> size_type {
            const size_type old_count = this->count_;
            const const_iterator first(this->lower_position(key));
            const const_iterator last(this->upper_position(key));
            this->erase(first, last);
            return old_count - this->count_;
        }

        template<typename K>
        [[nodiscard]]
        constexpr auto extract_key(const K& key) -> node_type {
            const position found = this->find_position(key);
            if (!found.has_value()) {
                return node_type();
            }
            return this->extract(const_iterator(found));
        }

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr b_tree() noexcept(
            std::is_nothrow_default_constructible_v<key_compare> &&
            std::is_nothrow_copy_constructible_v<key_compare> &&
            std::is_nothrow_default_constructible_v<allocator_type>
        ) : b_tree(key_compare()) {}

        constexpr explicit b_tree(
            const key_compare& comp,
            const allocator_type& alloc = allocator_type()
        ) noexcept(
            std::is_nothrow_copy_constructible_v<key_compare>
        ) : comp(comp), alloc(alloc) {}

        constexpr explicit b_tree(const allocator_type& alloc)
            : b_tree(key_compare(), alloc) {}

        template<std::input_iterator InputIt>
        constexpr b_tree(
            InputIt first,
            InputIt last,
            const key_compare& comp = key_compare(),
            const allocator_type& alloc = allocator_type()
        ) : b_tree(comp, alloc) {
            this->insert_from(std::move(first), std::move(last));
        }

        template<std::input_iterator InputIt>
        constexpr b_tree(
            InputIt first,
            InputIt last,
            const allocator_type& alloc
        ) : b_tree(
                std::move(first),
                std::move(last),
                key_compare(),
                alloc
            ) {}

        template<detail::b_tree::container_compatible_range<Key> R>
        constexpr b_tree(
            std::from_range_t,
            R&& range,
            const key_compare& comp = key_compare(),
            const allocator_type& alloc = allocator_type()
        ) : b_tree(comp, alloc) {
            this->insert_range(std::forward<R>(range));
        }

        template<detail::b_tree::container_compatible_range<Key> R>
        constexpr b_tree(
            std::from_range_t,
            R&& range,
            const allocator_type& alloc
        ) : b_tree(
                std::from_range,
                std::forward<R>(range),
                key_compare(),
                alloc
            ) {}

        constexpr b_tree(
            const std::initializer_list<value_type> values,
            const key_compare& comp = key_compare(),
            const allocator_type& alloc = allocator_type()
        ) : b_tree(comp, alloc) {
            this->insert_from(values.begin(), values.end());
        }

        constexpr b_tree(
            const std::initializer_list<value_type> values,
            const allocator_type& alloc
        ) : b_tree(values, key_compare(), alloc) {}

        constexpr b_tree(const b_tree& other)
            : b_tree(
                other,
                alloc_traits::select_on_container_copy_construction(
                    other.alloc
                )
            ) {}

        constexpr b_tree(
            const b_tree& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : b_tree(other.comp, alloc) {
            this->clone_nodes(other);
        }

        // Copies the comparator, so that `other` can still be used.
        constexpr b_tree(b_tree&& other) noexcept(
            std::is_nothrow_copy_constructible_v<key_compare>
        ) : comp(other.comp), alloc(std::move(other.alloc)) {
            this->swap_nodes(other);
        }

        // Takes `other`'s nodes if `alloc` can free them, and otherwise moves
        // its elements one by one. Either way, `other` is left empty.
        constexpr b_tree(
            b_tree&& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : b_tree(other.comp, alloc) {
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
        constexpr ~b_tree() { this->clear(); }

        // ── Operators ───────────────────────────────────────────────────────
        // If copying an element throws, this tree is unchanged.
        constexpr auto operator=(const b_tree& other) -> b_tree& {
            if (this == std::addressof(other)) {
                return *this;
            }

            constexpr bool propagate =
                alloc_traits::propagate_on_container_copy_assignment::value;

            b_tree copy(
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

        constexpr auto operator=(b_tree&& other) noexcept(
            alloc_traits::is_always_equal::value &&
            std::is_nothrow_move_assignable_v<key_compare>
        ) -> b_tree& {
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
                    b_tree moved(std::move(other), this->alloc);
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
        ) -> b_tree& {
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
            return this->comp;
        }

        // Iterators visit the elements in order.
        [[nodiscard]]
        constexpr auto begin() const noexcept -> const_iterator {
            return const_iterator(this->first_position());
        }

        [[nodiscard]]
        constexpr auto cbegin() const noexcept -> const_iterator {
            return this->begin();
        }

        [[nodiscard]]
        constexpr auto end() const noexcept -> const_iterator {
            return const_iterator(this->end_position());
        }

        [[nodiscard]]
        constexpr auto cend() const noexcept -> const_iterator {
            return this->end();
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
                alloc_traits::max_size(this->alloc),
                static_cast<size_type>(
                    std::numeric_limits<difference_type>::max()
                ) / sizeof(value_type)
            );
        }

        // Inserting does nothing if an equivalent key is already here. It
        // returns the element with that key, and whether it was inserted. If
        // inserting one element throws, the tree is unchanged.
        template<typename... Args>
        constexpr auto emplace(Args&&... args) -> std::pair<iterator, bool> {
            node_type made(
                this->alloc,
                std::in_place,
                std::forward<Args>(args)...
            );
            return this->insert_node_at(
                this->find_vacancy(std::as_const(made.value())),
                made
            );
        }

        // A hint is the position to try inserting before. It only affects
        // how long inserting takes.
        template<typename... Args>
        constexpr auto emplace_hint(
            const const_iterator hint,
            Args&&... args
        ) -> iterator {
            return this->insert(
                hint,
                node_type(
                    this->alloc,
                    std::in_place,
                    std::forward<Args>(args)...
                )
            );
        }

        constexpr auto insert(
            const value_type& value
        ) -> std::pair<iterator, bool> {
            return this->insert_at(this->find_vacancy(value), value);
        }

        constexpr auto insert(
            value_type&& value
        ) -> std::pair<iterator, bool> {
            return this->insert_at(
                this->find_vacancy(value),
                std::move(value)
            );
        }

        // Only makes an element from `key` if it will be inserted.
        template<typename K>
        requires detail::b_tree::transparent<Compare>
        constexpr auto insert(K&& key) -> std::pair<iterator, bool> {
            return this->insert_at(
                this->find_vacancy(key),
                std::forward<K>(key)
            );
        }

        constexpr auto insert(
            const const_iterator hint,
            const value_type& value
        ) -> iterator {
            return this->insert_at(
                this->find_vacancy(hint.position_, value),
                value
            ).first;
        }

        constexpr auto insert(
            const const_iterator hint,
            value_type&& value
        ) -> iterator {
            return this->insert_at(
                this->find_vacancy(hint.position_, value),
                std::move(value)
            ).first;
        }

        template<typename K>
        requires detail::b_tree::transparent_key<
            K,
            Compare,
            const_iterator
        >
        constexpr auto insert(
            const const_iterator hint,
            K&& key
        ) -> iterator {
            return this->insert_at(
                this->find_vacancy(hint.position_, key),
                std::forward<K>(key)
            ).first;
        }

        template<std::input_iterator InputIt>
        constexpr void insert(InputIt first, InputIt last) {
            this->insert_from(std::move(first), std::move(last));
        }

        constexpr void insert(const std::initializer_list<value_type> values) {
            this->insert_from(values.begin(), values.end());
        }

        template<detail::b_tree::container_compatible_range<Key> R>
        constexpr void insert_range(R&& range) {
            this->insert_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        // Inserts an extracted element, whose allocator must equal this
        // tree's. If its key is already here, the handle is given back.
        constexpr auto insert(node_type&& node) -> insert_return_type {
            if (node.empty()) {
                return {this->end(), false, node_type()};
            }

            const auto [position, inserted] = this->insert_node_at(
                this->find_vacancy(node.value()),
                node
            );
            return {position, inserted, std::move(node)};
        }

        // Leaves the element in `node` if its key is already here.
        constexpr auto insert(
            const const_iterator hint,
            node_type&& node
        ) -> iterator {
            if (node.empty()) {
                return this->end();
            }

            return this->insert_node_at(
                this->find_vacancy(hint.position_, node.value()),
                node
            ).first;
        }

        // Moves the element at `where`, which must exist, out of the tree.
        [[nodiscard]]
        constexpr auto extract(const const_iterator where) -> node_type {
            node_type taken(
                this->alloc,
                std::in_place,
                std::move(where.position_.value())
            );
            this->detach(where.position_);
            return taken;
        }

        // Returns an empty handle if `key` isn't here.
        [[nodiscard]]
        constexpr auto extract(const key_type& key) -> node_type {
            return this->extract_key(key);
        }

        template<typename K>
        requires detail::b_tree::transparent_key<
            K,
            Compare,
            const_iterator
        >
        [[nodiscard]]
        constexpr auto extract(K&& key) -> node_type {
            return this->extract_key(key);
        }

        // Moves the elements of `source` whose keys aren't here into this
        // tree. The two trees' allocators must be equal. If this throws, every
        // element is still in one tree or the other.
        template<typename OtherCompare>
        constexpr void merge(
            b_tree<Key, OtherCompare, Allocator>& source
        ) {
            position from = source.first_position();
            while (from.has_value()) {
                const vacancy found = this->find_vacancy(
                    this->end_position(),
                    std::as_const(from.value())
                );
                if (found.is_taken) {
                    from = from.next();
                } else {
                    this->attach(found.where, from.value());
                    from = source.detach(from);
                }
            }
        }

        template<typename OtherCompare>
        constexpr void merge(
            b_tree<Key, OtherCompare, Allocator>&& source
        ) {
            this->merge(source);
        }

        // Removes the element at `where`, which must exist, and returns the
        // one after it.
        constexpr auto erase(const const_iterator where) noexcept -> iterator {
            return iterator(this->detach(where.position_));
        }

        // Removes the elements of `[first, last)`, and returns the one that
        // was at `last`.
        constexpr auto erase(
            const_iterator first,
            const const_iterator last
        ) noexcept -> iterator {
            if (first == this->begin() && last == this->end()) {
                this->clear();
                return this->end();
            }

            // Erasing invalidates `last`, so count the elements beforehand.
            for (auto left = std::distance(first, last); left > 0; --left) {
                first = this->erase(first);
            }
            return first;
        }

        // Removes the element equivalent to `key`, and returns how many were
        // removed.
        constexpr auto erase(const key_type& key) -> size_type {
            return this->erase_key(key);
        }

        // A transparent comparator may find several elements equivalent to
        // `key`. This removes them all.
        template<typename K>
        requires detail::b_tree::transparent_key<
            K,
            Compare,
            const_iterator
        >
        constexpr auto erase(K&& key) -> size_type {
            return this->erase_key(key);
        }

        constexpr void swap(b_tree& other) noexcept(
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
            node* const old_root = this->root;
            this->forget_nodes();
            if (old_root != nullptr) {
                this->free_subtree(old_root);
            }
        }

        // Each of these lookups also takes anything the comparator can
        // compare with a key, if the comparator is transparent.
        [[nodiscard]]
        constexpr auto find(const key_type& key) const -> const_iterator {
            return const_iterator(this->find_position(key));
        }

        template<typename K>
        requires detail::b_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto find(const K& key) const -> const_iterator {
            return const_iterator(this->find_position(key));
        }

        [[nodiscard]]
        constexpr auto count(const key_type& key) const -> size_type {
            return this->contains(key) ? 1 : 0;
        }

        template<typename K>
        requires detail::b_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto count(const K& key) const -> size_type {
            const auto [first, last] = this->equal_range(key);
            return static_cast<size_type>(std::distance(first, last));
        }

        [[nodiscard]]
        constexpr auto contains(const key_type& key) const -> bool {
            return this->find_vacancy(key).is_taken;
        }

        template<typename K>
        requires detail::b_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto contains(const K& key) const -> bool {
            return this->find_vacancy(key).is_taken;
        }

        // The first element that is not before `key`.
        [[nodiscard]]
        constexpr auto lower_bound(
            const key_type& key
        ) const -> const_iterator {
            return const_iterator(this->lower_position(key));
        }

        template<typename K>
        requires detail::b_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto lower_bound(const K& key) const -> const_iterator {
            return const_iterator(this->lower_position(key));
        }

        // The first element that is after `key`.
        [[nodiscard]]
        constexpr auto upper_bound(
            const key_type& key
        ) const -> const_iterator {
            return const_iterator(this->upper_position(key));
        }

        template<typename K>
        requires detail::b_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto upper_bound(const K& key) const -> const_iterator {
            return const_iterator(this->upper_position(key));
        }

        // The elements equivalent to `key`, as a first and last position.
        [[nodiscard]]
        constexpr auto equal_range(
            const key_type& key
        ) const -> std::pair<const_iterator, const_iterator> {
            return {this->lower_bound(key), this->upper_bound(key)};
        }

        template<typename K>
        requires detail::b_tree::transparent<Compare>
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
        typename Compare = std::less<std::iter_value_t<InputIt>>,
        detail::b_tree::allocator_like Alloc =
            std::allocator<std::iter_value_t<InputIt>>
    >
    requires (!detail::b_tree::allocator_like<Compare>)
    b_tree(InputIt, InputIt, Compare = Compare(), Alloc = Alloc())
        -> b_tree<std::iter_value_t<InputIt>, Compare, Alloc>;

    template<
        std::input_iterator InputIt,
        detail::b_tree::allocator_like Alloc
    >
    b_tree(InputIt, InputIt, Alloc)
        -> b_tree<
            std::iter_value_t<InputIt>,
            std::less<std::iter_value_t<InputIt>>,
            Alloc
        >;

    template<
        std::ranges::input_range R,
        typename Compare = std::less<std::ranges::range_value_t<R>>,
        detail::b_tree::allocator_like Alloc =
            std::allocator<std::ranges::range_value_t<R>>
    >
    requires (!detail::b_tree::allocator_like<Compare>)
    b_tree(
        std::from_range_t,
        R&&,
        Compare = Compare(),
        Alloc = Alloc()
    ) -> b_tree<std::ranges::range_value_t<R>, Compare, Alloc>;

    template<
        std::ranges::input_range R,
        detail::b_tree::allocator_like Alloc
    >
    b_tree(std::from_range_t, R&&, Alloc)
        -> b_tree<
            std::ranges::range_value_t<R>,
            std::less<std::ranges::range_value_t<R>>,
            Alloc
        >;

    template<
        typename Key,
        typename Compare = std::less<Key>,
        detail::b_tree::allocator_like Alloc = std::allocator<Key>
    >
    requires (!detail::b_tree::allocator_like<Compare>)
    b_tree(
        std::initializer_list<Key>,
        Compare = Compare(),
        Alloc = Alloc()
    ) -> b_tree<Key, Compare, Alloc>;

    template<
        typename Key,
        detail::b_tree::allocator_like Alloc
    >
    b_tree(std::initializer_list<Key>, Alloc)
        -> b_tree<Key, std::less<Key>, Alloc>;

    // ── Operators ───────────────────────────────────────────────────────────
    // Trees are compared by their elements, whatever their shapes.
    template<typename Key, typename Compare, typename Allocator>
    requires std::equality_comparable<Key>
    [[nodiscard]]
    constexpr auto operator==(
        const b_tree<Key, Compare, Allocator>& lhs,
        const b_tree<Key, Compare, Allocator>& rhs
    ) -> bool {
        return lhs.size() == rhs.size() &&
            std::equal(lhs.begin(), lhs.end(), rhs.begin());
    }

    // Compares element by element. Elements are ordered with `<=>` when they
    // have it, and otherwise with `<`, not with the trees' comparator.
    template<typename Key, typename Compare, typename Allocator>
    requires requires(const Key& value) {
        { value < value } -> std::convertible_to<bool>;
    }
    [[nodiscard]]
    constexpr auto operator<=>(
        const b_tree<Key, Compare, Allocator>& lhs,
        const b_tree<Key, Compare, Allocator>& rhs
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
    template<typename Key, typename Compare, typename Allocator>
    constexpr void swap(
        b_tree<Key, Compare, Allocator>& lhs,
        b_tree<Key, Compare, Allocator>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }

    // Removes every element for which `pred` is true, and returns how many.
    template<
        typename Key,
        typename Compare,
        typename Allocator,
        typename Predicate
    >
    constexpr auto erase_if(
        b_tree<Key, Compare, Allocator>& container,
        Predicate pred
    ) -> typename b_tree<Key, Compare, Allocator>::size_type {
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
    template<typename Key, typename Compare = std::less<Key>>
    using b_tree = containers::b_tree<
        Key,
        Compare,
        std::pmr::polymorphic_allocator<Key>
    >;
} // namespace containers::pmr

#endif // #ifndef CONTAINERS_B_TREE_HPP
