#ifndef CONTAINERS_B_PLUS_TREE_HPP
#define CONTAINERS_B_PLUS_TREE_HPP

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
#include "containers/detail/b_plus_tree/branch_node.hpp"
#include "containers/detail/b_plus_tree/concepts.hpp"
#include "containers/detail/b_plus_tree/const_iterator.hpp"
#include "containers/detail/b_plus_tree/insert_return.hpp"
#include "containers/detail/b_plus_tree/leaf_node.hpp"
#include "containers/detail/b_plus_tree/node_base.hpp"
#include "containers/detail/b_plus_tree/node_handle.hpp"
#include "containers/detail/b_plus_tree/position.hpp"
#include "containers/detail/b_plus_tree/separator.hpp"
#include "containers/detail/synth_three_way_fn.hpp"

namespace containers {
    // ── `class b_plus_tree` Definition ──────────────────────────────────────
    // A sorted container of unique keys, with the same interface as
    // `std::set<Key, Compare, Allocator>`.
    //
    // All elements are in the leaves, many to each, and the leaves are linked
    // in order. The branches above them only have separators to search with.
    // Every node but the root stays at least half full, and all leaves are at
    // the same depth, so finding, inserting and erasing all take logarithmic
    // time, and visit far fewer nodes than in a binary tree.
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
    class b_plus_tree {
        static_assert(
            std::is_same_v<typename Allocator::value_type, Key>,
            "containers::b_plus_tree: Allocator::value_type must be Key"
        );

        static_assert(
            std::is_nothrow_move_constructible_v<Key>,
            "containers::b_plus_tree: Key's move constructor must be noexcept"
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
            detail::b_plus_tree::const_iterator<Key, Allocator>;

        // Elements can't be changed in place, so both are the same type.
        using iterator = const_iterator;

        using reverse_iterator = std::reverse_iterator<iterator>;

        using const_reverse_iterator = std::reverse_iterator<const_iterator>;

        using node_type =
            detail::b_plus_tree::node_handle<Key, Allocator>;

        using insert_return_type =
            detail::b_plus_tree::insert_return<iterator, node_type>;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using alloc_traits = std::allocator_traits<allocator_type>;

        using node_base = detail::b_plus_tree::node_base;

        using leaf_node = detail::b_plus_tree::leaf_node<value_type>;

        using branch_node = detail::b_plus_tree::branch_node<value_type>;

        using separator = detail::b_plus_tree::separator<value_type>;

        using position = detail::b_plus_tree::position<value_type>;

        // ── `struct vacancy` Definition ─────────────────────────────────────
        // The place in the tree where a key belongs. If `is_taken`, an
        // equivalent key is already there.
        struct vacancy {
            // ── Fields ──────────────────────────────────────────────────────
            position where;

            bool is_taken;
        };

        // ── Friends ─────────────────────────────────────────────────────────
        // `merge` takes elements from trees with other comparators.
        template<typename, typename, typename>
        friend class b_plus_tree;

        // ── Fields ──────────────────────────────────────────────────────────
        [[no_unique_address]]
        key_compare comp;

        [[no_unique_address]]
        allocator_type alloc;

        // These are all null if the tree is empty.
        node_base* root = nullptr;

        leaf_node* first_leaf = nullptr;

        leaf_node* last_leaf = nullptr;

        size_type count_ = 0;

        // ── Static Methods (Private) ────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto as_leaf(
            node_base* const node
        ) noexcept -> leaf_node* {
            return static_cast<leaf_node*>(node);
        }

        [[nodiscard]]
        static constexpr auto as_branch(
            node_base* const node
        ) noexcept -> branch_node* {
            return static_cast<branch_node*>(node);
        }

        // A separator to put before `node`, which must not be empty.
        [[nodiscard]]
        static constexpr auto first_separator(
            node_base* const node
        ) noexcept -> separator {
            if (node->is_leaf) {
                return separator(as_leaf(node));
            }
            return as_branch(node)->entry(0).separator;
        }

        // The first index from `first` up to `last` for which `pred` is
        // false, or `last` if there is none. `pred` must be true for every
        // index before that one, and false for every index after it.
        template<typename Predicate>
        [[nodiscard]]
        static constexpr auto partition_index(
            std::size_t first,
            std::size_t last,
            Predicate pred
        ) -> std::size_t {
            while (first != last) {
                const std::size_t middle = first + (last - first) / 2;
                if (pred(middle)) {
                    first = middle + 1;
                } else {
                    last = middle;
                }
            }
            return first;
        }

        // ── Methods (Private) ───────────────────────────────────────────────
        // Whether `lhs` is ordered before `rhs`.
        template<typename T, typename U>
        [[nodiscard]]
        constexpr auto precedes(const T& lhs, const U& rhs) const -> bool {
            return static_cast<bool>(this->comp(lhs, rhs));
        }

        [[nodiscard]]
        constexpr auto end_position() const noexcept -> position {
            if (this->last_leaf == nullptr) {
                return {};
            }
            return {this->last_leaf, this->last_leaf->count};
        }

        // The position after the last element for which `pred` is true, from
        // the root down. `pred` must be true for every element before that
        // one, and false for every element after it. The position is in the
        // same leaf as that element, so it may be the leaf's end.
        template<typename Predicate>
        [[nodiscard]]
        constexpr auto partition_position(Predicate pred) const -> position {
            node_base* node = this->root;
            if (node == nullptr) {
                return {};
            }

            while (!node->is_leaf) {
                branch_node* const branch = as_branch(node);
                const std::size_t after = partition_index(
                    1,
                    branch->count,
                    [&](const std::size_t i) {
                        return pred(branch->entry(i).separator.key());
                    }
                );
                node = branch->child(after - 1);
            }

            leaf_node* const leaf = as_leaf(node);
            const std::size_t index = partition_index(
                0,
                leaf->count,
                [&](const std::size_t i) {
                    return pred(std::as_const(leaf->value(i)));
                }
            );
            return {leaf, index};
        }

        // Finds where `key` belongs, from the root down.
        template<typename K>
        [[nodiscard]]
        constexpr auto find_vacancy(const K& key) const -> vacancy {
            const position where = this->partition_position(
                [&](const value_type& value) {
                    return this->precedes(value, key);
                }
            );

            const position following = where.normalized();
            if (
                following.has_value() &&
                !this->precedes(key, std::as_const(following.value()))
            ) {
                return {following, true};
            }
            return {where, false};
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
                if (hint.is_first()) {
                    return {hint, false};
                }

                position previous = hint.previous();
                if (this->precedes(std::as_const(previous.value()), key)) {
                    // This may be the end of the leaf before `hint`'s, which
                    // keeps `hint` the first element of its own.
                    ++previous.index;
                    return {previous, false};
                }
            }
            return this->find_vacancy(key);
        }

        // Makes a `leaf_node` or `branch_node` with nothing in it.
        template<typename Node>
        [[nodiscard]]
        constexpr auto make_node() -> Node* {
            using node_allocator_type =
                alloc_traits::template rebind_alloc<Node>;
            using node_alloc_traits =
                std::allocator_traits<node_allocator_type>;

            node_allocator_type node_alloc(this->alloc);
            return std::construct_at(
                std::to_address(node_alloc_traits::allocate(node_alloc, 1))
            );
        }

        // Frees a node, but not its elements or children.
        template<typename Node>
        constexpr void free_node(Node* const node) noexcept {
            using node_allocator_type =
                alloc_traits::template rebind_alloc<Node>;
            using node_alloc_traits =
                std::allocator_traits<node_allocator_type>;
            using node_pointer = node_alloc_traits::pointer;

            node_allocator_type node_alloc(this->alloc);
            const node_pointer p =
                std::pointer_traits<node_pointer>::pointer_to(*node);
            std::destroy_at(node);
            node_alloc_traits::deallocate(node_alloc, p, 1);
        }

        // Frees a node with all of the elements and nodes under it.
        constexpr void free_subtree(node_base* const node) noexcept {
            if (node->is_leaf) {
                leaf_node* const leaf = as_leaf(node);
                for (std::size_t i = 0; i < leaf->count; ++i) {
                    this->destroy_value(leaf, i);
                }
                this->free_node(leaf);
                return;
            }

            branch_node* const branch = as_branch(node);
            for (std::size_t i = 0; i < branch->count; ++i) {
                this->free_subtree(branch->child(i));
            }
            this->free_node(branch);
        }

        // Constructs an element in an empty slot. This and the next three
        // leave the leaves' counts for the caller to correct.
        template<typename... Args>
        constexpr void construct_value(
            leaf_node* const leaf,
            const std::size_t index,
            Args&&... args
        ) {
            alloc_traits::construct(
                this->alloc,
                std::addressof(leaf->value(index)),
                std::forward<Args>(args)...
            );
        }

        constexpr void destroy_value(
            leaf_node* const leaf,
            const std::size_t index
        ) noexcept {
            alloc_traits::destroy(
                this->alloc,
                std::addressof(leaf->value(index))
            );
        }

        // Moves an element from one slot to another, which must be empty.
        constexpr void relocate(
            leaf_node* const from,
            const std::size_t from_index,
            leaf_node* const to,
            const std::size_t to_index
        ) noexcept {
            this->construct_value(
                to,
                to_index,
                std::move(from->value(from_index))
            );
            this->destroy_value(from, from_index);
        }

        // Moves the elements from `index` on one slot up, which leaves the
        // slot at `index` empty.
        constexpr void open_gap(
            leaf_node* const leaf,
            const std::size_t index
        ) noexcept {
            for (std::size_t i = leaf->count; i > index; --i) {
                this->relocate(leaf, i - 1, leaf, i);
            }
        }

        // Moves the elements after `index`, whose slot must be empty, one
        // slot down.
        constexpr void close_gap(
            leaf_node* const leaf,
            const std::size_t index
        ) noexcept {
            for (std::size_t i = index + 1; i < leaf->count; ++i) {
                this->relocate(leaf, i, leaf, i - 1);
            }
        }

        // Moves the second half of a leaf's elements to an empty one, and
        // links it in after the first.
        constexpr void move_half(
            leaf_node* const from,
            leaf_node* const to
        ) noexcept {
            constexpr std::size_t kept = leaf_node::least_count;
            for (std::size_t i = kept; i < from->count; ++i) {
                this->relocate(from, i, to, i - kept);
            }
            to->count = from->count - kept;
            from->count = kept;

            to->link_after(from);
            if (from == this->last_leaf) {
                this->last_leaf = to;
            }
        }

        // Moves the second half of a branch's children to an empty one.
        constexpr void move_half(
            branch_node* const from,
            branch_node* const to
        ) noexcept {
            constexpr std::size_t kept = branch_node::least_count;
            for (std::size_t i = kept; i < from->count; ++i) {
                to->push_back(from->entry(i));
            }
            from->count = kept;
        }

        // Splits a full node in two, which may split the branches above it
        // first. If allocating throws, every element is still in its place.
        template<typename Node>
        constexpr void split(Node* const node) {
            if (node->has_parent() && as_branch(node->parent)->is_full()) {
                this->split(as_branch(node->parent));
            }

            Node* const added = this->template make_node<Node>();
            if (!node->has_parent()) {
                branch_node* new_root;
                try {
                    new_root = this->template make_node<branch_node>();
                } catch (...) {
                    this->free_node(added);
                    throw;
                }
                new_root->push_back({first_separator(node), node});
                this->root = new_root;
            }

            this->move_half(node, added);
            branch_node* const parent = as_branch(node->parent);
            parent->insert(
                parent->index_of(node) + 1,
                {first_separator(added), added}
            );
        }

        // Makes sure that there is room to insert at `where`, and returns
        // the position to use instead, which may be in a new leaf.
        [[nodiscard]]
        constexpr auto make_room(const position where) -> position {
            leaf_node* const leaf = where.leaf;
            if (leaf == nullptr) {
                this->first_leaf = this->template make_node<leaf_node>();
                this->last_leaf = this->first_leaf;
                this->root = this->first_leaf;
                return {this->first_leaf, 0};
            }

            if (!leaf->is_full()) {
                return where;
            }

            this->split(leaf);
            if (where.index <= leaf->count) {
                return where;
            }
            return {leaf->next, where.index - leaf->count};
        }

        // Moves an element into its place in the tree. If allocating throws,
        // neither the tree nor `value` is changed.
        constexpr auto attach(
            const position where,
            value_type& value
        ) -> position {
            const position made = this->make_room(where);
            this->open_gap(made.leaf, made.index);
            this->construct_value(made.leaf, made.index, std::move(value));
            ++made.leaf->count;
            ++this->count_;
            return made;
        }

        // Destroys the element at `where`, which must exist, and returns the
        // position of the element after it.
        constexpr auto detach(position where) noexcept -> position {
            leaf_node* const leaf = where.leaf;
            this->destroy_value(leaf, where.index);
            this->close_gap(leaf, where.index);
            --leaf->count;
            --this->count_;

            if (!leaf->has_parent()) {
                if (leaf->count == 0) {
                    this->forget_nodes();
                    this->free_node(leaf);
                    return {};
                }
                return where;
            }

            if (where.index == 0) {
                this->update_separator(leaf);
            }
            if (leaf->count < leaf_node::least_count) {
                where = this->refill(where);
            }
            return where.normalized();
        }

        // Corrects the separator that was made from `leaf`, whose first
        // element has changed. It is in the lowest branch above that has
        // `leaf` under any child but the first.
        constexpr void update_separator(leaf_node* const leaf) noexcept {
            node_base* node = leaf;
            while (node->has_parent()) {
                branch_node* const parent = as_branch(node->parent);
                if (parent->child(0) != node) {
                    parent->entry(parent->index_of(node)).separator =
                        separator(leaf);
                    return;
                }
                node = parent;
            }
        }

        // Brings a leaf that is one element short back to the least it can
        // hold, with an element from the leaf beside it, or by merging the
        // two if that one has none to spare. Returns where the element at
        // `where` is now.
        constexpr auto refill(const position where) noexcept -> position {
            leaf_node* const leaf = where.leaf;
            branch_node* const parent = as_branch(leaf->parent);
            const std::size_t index = parent->index_of(leaf);

            if (index == 0) {
                leaf_node* const right = leaf->next;
                if (right->count == leaf_node::least_count) {
                    this->merge_into_previous(right, parent, 1);
                    return where;
                }

                this->relocate(right, 0, leaf, leaf->count);
                ++leaf->count;
                this->close_gap(right, 0);
                --right->count;
                parent->entry(1).separator = separator(right);
                return where;
            }

            leaf_node* const left = leaf->previous;
            if (left->count == leaf_node::least_count) {
                const position moved{left, left->count + where.index};
                this->merge_into_previous(leaf, parent, index);
                return moved;
            }

            this->open_gap(leaf, 0);
            this->relocate(left, left->count - 1, leaf, 0);
            ++leaf->count;
            --left->count;
            parent->entry(index).separator = separator(leaf);
            return {leaf, where.index + 1};
        }

        // Does the same for a branch that is one child short.
        constexpr void refill(branch_node* const branch) noexcept {
            branch_node* const parent = as_branch(branch->parent);
            const std::size_t index = parent->index_of(branch);

            // A branch's first separator may be out of date, but the parent
            // has the right one.
            if (index == 0) {
                branch_node* const right = as_branch(parent->child(1));
                if (right->count == branch_node::least_count) {
                    this->merge_into_previous(right, parent, 1);
                    return;
                }

                branch->push_back(
                    {parent->entry(1).separator, right->child(0)}
                );
                right->erase(0);
                parent->entry(1).separator = first_separator(right);
                return;
            }

            branch_node* const left = as_branch(parent->child(index - 1));
            if (left->count == branch_node::least_count) {
                this->merge_into_previous(branch, parent, index);
                return;
            }

            branch->entry(0).separator = parent->entry(index).separator;
            branch->insert(0, left->entry(left->count - 1));
            left->erase(left->count - 1);
            parent->entry(index).separator = first_separator(branch);
        }

        // Moves everything in a node to the end of the one before it, and
        // frees it. `index` is where it is in `parent`, and isn't 0.
        constexpr void merge_into_previous(
            leaf_node* const leaf,
            branch_node* const parent,
            const std::size_t index
        ) noexcept {
            leaf_node* const left = leaf->previous;
            for (std::size_t i = 0; i < leaf->count; ++i) {
                this->relocate(leaf, i, left, left->count + i);
            }
            left->count += leaf->count;

            if (leaf == this->last_leaf) {
                this->last_leaf = left;
            }
            leaf->unlink();
            this->free_node(leaf);
            this->remove_child(parent, index);
        }

        constexpr void merge_into_previous(
            branch_node* const branch,
            branch_node* const parent,
            const std::size_t index
        ) noexcept {
            branch_node* const left = as_branch(parent->child(index - 1));
            branch->entry(0).separator = parent->entry(index).separator;
            for (std::size_t i = 0; i < branch->count; ++i) {
                left->push_back(branch->entry(i));
            }
            this->free_node(branch);
            this->remove_child(parent, index);
        }

        // Forgets a child that has been freed, and refills `branch` if that
        // leaves it short. A root with one child left is replaced by it.
        constexpr void remove_child(
            branch_node* const branch,
            const std::size_t index
        ) noexcept {
            branch->erase(index);
            if (branch->has_parent()) {
                if (branch->count < branch_node::least_count) {
                    this->refill(branch);
                }
            } else if (branch->count == 1) {
                this->root = branch->child(0);
                this->root->parent = nullptr;
                this->free_node(branch);
            }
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
        constexpr void swap_nodes(b_plus_tree& other) noexcept {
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

            try {
                this->root = this->template clone_subtree<
                    std::is_lvalue_reference_v<Other>
                >(other.root);
            } catch (...) {
                this->forget_nodes();
                throw;
            }
            this->count_ = other.count_;
        }

        // Makes a copy of the subtree under `from`, which holds copies of its
        // elements if `Copy`, and otherwise the elements themselves. Its
        // leaves are linked in after this tree's last leaf.
        template<bool Copy>
        [[nodiscard]]
        constexpr auto clone_subtree(node_base* const from) -> node_base* {
            if (from->is_leaf) {
                return this->template clone_leaf<Copy>(as_leaf(from));
            }

            branch_node* const made = this->template make_node<branch_node>();
            try {
                for (std::size_t i = 0; i < from->count; ++i) {
                    node_base* const child = this->template clone_subtree<
                        Copy
                    >(as_branch(from)->child(i));
                    made->push_back({first_separator(child), child});
                }
            } catch (...) {
                this->free_subtree(made);
                throw;
            }
            return made;
        }

        template<bool Copy>
        [[nodiscard]]
        constexpr auto clone_leaf(leaf_node* const from) -> leaf_node* {
            leaf_node* const made = this->template make_node<leaf_node>();
            try {
                for (; made->count < from->count; ++made->count) {
                    value_type& value = from->value(made->count);
                    if constexpr (Copy) {
                        this->construct_value(
                            made,
                            made->count,
                            std::as_const(value)
                        );
                    } else {
                        this->construct_value(
                            made,
                            made->count,
                            std::move(value)
                        );
                    }
                }
            } catch (...) {
                this->free_subtree(made);
                throw;
            }

            if (this->last_leaf == nullptr) {
                this->first_leaf = made;
            } else {
                made->link_after(this->last_leaf);
            }
            this->last_leaf = made;
            return made;
        }

        // The first position whose element is not before `key`.
        template<typename K>
        [[nodiscard]]
        constexpr auto lower_position(const K& key) const -> position {
            return this->partition_position(
                [&](const value_type& value) {
                    return this->precedes(value, key);
                }
            ).normalized();
        }

        // The first position whose element is after `key`.
        template<typename K>
        [[nodiscard]]
        constexpr auto upper_position(const K& key) const -> position {
            return this->partition_position(
                [&](const value_type& value) {
                    return !this->precedes(key, value);
                }
            ).normalized();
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
        constexpr b_plus_tree() noexcept(
            std::is_nothrow_default_constructible_v<key_compare> &&
            std::is_nothrow_copy_constructible_v<key_compare> &&
            std::is_nothrow_default_constructible_v<allocator_type>
        ) : b_plus_tree(key_compare()) {}

        constexpr explicit b_plus_tree(
            const key_compare& comp,
            const allocator_type& alloc = allocator_type()
        ) noexcept(
            std::is_nothrow_copy_constructible_v<key_compare>
        ) : comp(comp), alloc(alloc) {}

        constexpr explicit b_plus_tree(const allocator_type& alloc)
            : b_plus_tree(key_compare(), alloc) {}

        template<std::input_iterator InputIt>
        constexpr b_plus_tree(
            InputIt first,
            InputIt last,
            const key_compare& comp = key_compare(),
            const allocator_type& alloc = allocator_type()
        ) : b_plus_tree(comp, alloc) {
            this->insert_from(std::move(first), std::move(last));
        }

        template<std::input_iterator InputIt>
        constexpr b_plus_tree(
            InputIt first,
            InputIt last,
            const allocator_type& alloc
        ) : b_plus_tree(
                std::move(first),
                std::move(last),
                key_compare(),
                alloc
            ) {}

        template<detail::b_plus_tree::container_compatible_range<Key> R>
        constexpr b_plus_tree(
            std::from_range_t,
            R&& range,
            const key_compare& comp = key_compare(),
            const allocator_type& alloc = allocator_type()
        ) : b_plus_tree(comp, alloc) {
            this->insert_range(std::forward<R>(range));
        }

        template<detail::b_plus_tree::container_compatible_range<Key> R>
        constexpr b_plus_tree(
            std::from_range_t,
            R&& range,
            const allocator_type& alloc
        ) : b_plus_tree(
                std::from_range,
                std::forward<R>(range),
                key_compare(),
                alloc
            ) {}

        constexpr b_plus_tree(
            const std::initializer_list<value_type> values,
            const key_compare& comp = key_compare(),
            const allocator_type& alloc = allocator_type()
        ) : b_plus_tree(comp, alloc) {
            this->insert_from(values.begin(), values.end());
        }

        constexpr b_plus_tree(
            const std::initializer_list<value_type> values,
            const allocator_type& alloc
        ) : b_plus_tree(values, key_compare(), alloc) {}

        constexpr b_plus_tree(const b_plus_tree& other)
            : b_plus_tree(
                other,
                alloc_traits::select_on_container_copy_construction(
                    other.alloc
                )
            ) {}

        constexpr b_plus_tree(
            const b_plus_tree& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : b_plus_tree(other.comp, alloc) {
            this->clone_nodes(other);
        }

        // Copies the comparator, so that `other` can still be used.
        constexpr b_plus_tree(b_plus_tree&& other) noexcept(
            std::is_nothrow_copy_constructible_v<key_compare>
        ) : comp(other.comp), alloc(std::move(other.alloc)) {
            this->swap_nodes(other);
        }

        // Takes `other`'s nodes if `alloc` can free them, and otherwise moves
        // its elements one by one. Either way, `other` is left empty.
        constexpr b_plus_tree(
            b_plus_tree&& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : b_plus_tree(other.comp, alloc) {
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
        constexpr ~b_plus_tree() { this->clear(); }

        // ── Operators ───────────────────────────────────────────────────────
        // If copying an element throws, this tree is unchanged.
        constexpr auto operator=(const b_plus_tree& other) -> b_plus_tree& {
            if (this == std::addressof(other)) {
                return *this;
            }

            constexpr bool propagate =
                alloc_traits::propagate_on_container_copy_assignment::value;

            b_plus_tree copy(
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

        constexpr auto operator=(b_plus_tree&& other) noexcept(
            alloc_traits::is_always_equal::value &&
            std::is_nothrow_move_assignable_v<key_compare>
        ) -> b_plus_tree& {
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
                    b_plus_tree moved(std::move(other), this->alloc);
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
        ) -> b_plus_tree& {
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
            return const_iterator(position{this->first_leaf, 0});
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
        requires detail::b_plus_tree::transparent<Compare>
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
        requires detail::b_plus_tree::transparent_key<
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

        template<detail::b_plus_tree::container_compatible_range<Key> R>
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
        requires detail::b_plus_tree::transparent_key<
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
            b_plus_tree<Key, OtherCompare, Allocator>& source
        ) {
            position from{source.first_leaf, 0};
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
            b_plus_tree<Key, OtherCompare, Allocator>&& source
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
        requires detail::b_plus_tree::transparent_key<
            K,
            Compare,
            const_iterator
        >
        constexpr auto erase(K&& key) -> size_type {
            return this->erase_key(key);
        }

        constexpr void swap(b_plus_tree& other) noexcept(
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
            node_base* const old_root = this->root;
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
        requires detail::b_plus_tree::transparent<Compare>
        [[nodiscard]]
        constexpr auto find(const K& key) const -> const_iterator {
            return const_iterator(this->find_position(key));
        }

        [[nodiscard]]
        constexpr auto count(const key_type& key) const -> size_type {
            return this->contains(key) ? 1 : 0;
        }

        template<typename K>
        requires detail::b_plus_tree::transparent<Compare>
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
        requires detail::b_plus_tree::transparent<Compare>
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
        requires detail::b_plus_tree::transparent<Compare>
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
        requires detail::b_plus_tree::transparent<Compare>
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
        requires detail::b_plus_tree::transparent<Compare>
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
        detail::b_plus_tree::allocator_like Alloc =
            std::allocator<std::iter_value_t<InputIt>>
    >
    requires (!detail::b_plus_tree::allocator_like<Compare>)
    b_plus_tree(InputIt, InputIt, Compare = Compare(), Alloc = Alloc())
        -> b_plus_tree<std::iter_value_t<InputIt>, Compare, Alloc>;

    template<
        std::input_iterator InputIt,
        detail::b_plus_tree::allocator_like Alloc
    >
    b_plus_tree(InputIt, InputIt, Alloc)
        -> b_plus_tree<
            std::iter_value_t<InputIt>,
            std::less<std::iter_value_t<InputIt>>,
            Alloc
        >;

    template<
        std::ranges::input_range R,
        typename Compare = std::less<std::ranges::range_value_t<R>>,
        detail::b_plus_tree::allocator_like Alloc =
            std::allocator<std::ranges::range_value_t<R>>
    >
    requires (!detail::b_plus_tree::allocator_like<Compare>)
    b_plus_tree(
        std::from_range_t,
        R&&,
        Compare = Compare(),
        Alloc = Alloc()
    ) -> b_plus_tree<std::ranges::range_value_t<R>, Compare, Alloc>;

    template<
        std::ranges::input_range R,
        detail::b_plus_tree::allocator_like Alloc
    >
    b_plus_tree(std::from_range_t, R&&, Alloc)
        -> b_plus_tree<
            std::ranges::range_value_t<R>,
            std::less<std::ranges::range_value_t<R>>,
            Alloc
        >;

    template<
        typename Key,
        typename Compare = std::less<Key>,
        detail::b_plus_tree::allocator_like Alloc = std::allocator<Key>
    >
    requires (!detail::b_plus_tree::allocator_like<Compare>)
    b_plus_tree(
        std::initializer_list<Key>,
        Compare = Compare(),
        Alloc = Alloc()
    ) -> b_plus_tree<Key, Compare, Alloc>;

    template<
        typename Key,
        detail::b_plus_tree::allocator_like Alloc
    >
    b_plus_tree(std::initializer_list<Key>, Alloc)
        -> b_plus_tree<Key, std::less<Key>, Alloc>;

    // ── Operators ───────────────────────────────────────────────────────────
    // Trees are compared by their elements, whatever their shapes.
    template<typename Key, typename Compare, typename Allocator>
    requires std::equality_comparable<Key>
    [[nodiscard]]
    constexpr auto operator==(
        const b_plus_tree<Key, Compare, Allocator>& lhs,
        const b_plus_tree<Key, Compare, Allocator>& rhs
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
        const b_plus_tree<Key, Compare, Allocator>& lhs,
        const b_plus_tree<Key, Compare, Allocator>& rhs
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
        b_plus_tree<Key, Compare, Allocator>& lhs,
        b_plus_tree<Key, Compare, Allocator>& rhs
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
        b_plus_tree<Key, Compare, Allocator>& container,
        Predicate pred
    ) -> typename b_plus_tree<Key, Compare, Allocator>::size_type {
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
    using b_plus_tree = containers::b_plus_tree<
        Key,
        Compare,
        std::pmr::polymorphic_allocator<Key>
    >;
} // namespace containers::pmr

#endif // #ifndef CONTAINERS_B_PLUS_TREE_HPP
