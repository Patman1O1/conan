#ifndef COLLECTIONS_BTREE_HPP
#define COLLECTIONS_BTREE_HPP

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
#include <optional>
#include <ranges>
#include <type_traits>
#include <utility>

// Local Includes
#include "collections/detail/btree/concepts.hpp"
#include "collections/detail/btree/const_iterator.hpp"
#include "collections/detail/btree/insert_return_type.hpp"
#include "collections/detail/btree/iterator.hpp"
#include "collections/detail/btree/node.hpp"
#include "collections/detail/btree/node_base.hpp"
#include "collections/detail/btree/node_handle.hpp"
#include "collections/detail/btree/synth_three_way_fn.hpp"

namespace collections {
    // ── Forward Declarations ────────────────────────────────────────────────
    template<typename T, typename Compare, typename Allocator>
    class btree;

    template<
        typename T,
        typename Compare = std::less<T>,
        typename Allocator = std::allocator<T>
    >
    class btree {
        // ── Friends ─────────────────────────────────────────────────────────
        // Trees that differ only by comparator can merge into each other.
        template<typename, typename, typename>
        friend class btree;

    public:
        // ── Aliases (Public) ────────────────────────────────────────────────
        using key_type = T;

        using value_type = T;

        using key_compare = Compare;

        using value_compare = Compare;

        using compare_type = Compare;

        using allocator_type = Allocator;

        using size_type = std::size_t;

        using difference_type = std::ptrdiff_t;

        using ator_traits = std::allocator_traits<allocator_type>;

        using pointer = ator_traits::pointer;

        using const_pointer = ator_traits::const_pointer;

        using reference = value_type&;

        using const_reference = const value_type&;

        using iterator = detail::btree::iterator<value_type, allocator_type>;

        using const_iterator = detail::btree::const_iterator<
            value_type,
            allocator_type
        >;

        using reverse_iterator = std::reverse_iterator<iterator>;

        using const_reverse_iterator = std::reverse_iterator<const_iterator>;

        using node_type = detail::btree::node_handle<
            value_type,
            allocator_type
        >;

        using insert_return_type = detail::btree::insert_return_type<
            iterator,
            node_type
        >;

    private:
        // ── Aliases (Private) ───────────────────────────────────────────────
        using node_base = detail::btree::node_base;

        using node = detail::btree::node<value_type>;

        using node_allocator_type = ator_traits::template rebind_alloc<node>;

        using node_ator_traits = std::allocator_traits<node_allocator_type>;

        // ── Fields ──────────────────────────────────────────────────────────
        // The root has no parent.
        node_base* root;

        // The smallest and largest elements, so `begin()`, `--end()` and
        // inserting at the end don't have to search for them. Both are null
        // when the tree is empty. `end()` is a null node, so the iterators
        // hold a pointer to `max_node` to step back from it.
        node_base* min_node;

        node_base* max_node;

        size_type sz;

        [[no_unique_address]]
        node_allocator_type alloc;

        [[no_unique_address]]
        compare_type cmp;

        // ── Methods (Private) ───────────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto value_of(
            const node_base* const x
        ) noexcept -> const value_type& {
            return static_cast<const node*>(x)->value;
        }

        // An iterator to `x`, or to the end if `x` is null. Iterators hold
        // non-`const` links even into a `const` tree; they only ever read
        // through them.
        [[nodiscard]]
        constexpr auto make_iterator(node_base* const x) noexcept -> iterator {
            return iterator(x, std::addressof(this->max_node));
        }

        [[nodiscard]]
        constexpr auto make_const_iterator(
            node_base* const x
        ) const noexcept -> const_iterator {
            return const_iterator(x, std::addressof(this->max_node));
        }

        // Empties the tree's links, as they are in an empty tree. Frees
        // nothing.
        constexpr void reset_links() noexcept {
            this->root = nullptr;
            this->min_node = nullptr;
            this->max_node = nullptr;
        }

        // Makes `new_root` the root of this tree, which must hold no nodes,
        // with `min` and `max` as its smallest and largest elements.
        constexpr void install(
            node_base* const new_root,
            node_base* const min,
            node_base* const max
        ) noexcept {
            if (new_root == nullptr) {
                this->reset_links();
                return;
            }

            new_root->parent = nullptr;
            this->root = new_root;
            this->min_node = min;
            this->max_node = max;
        }

        // Takes every node from `other`, which must use an equal allocator,
        // and leaves it empty. This tree must hold no nodes.
        constexpr void take_nodes(btree& other) noexcept {
            this->install(other.root, other.min_node, other.max_node);
            this->sz = std::exchange(other.sz, 0);
            other.reset_links();
        }

        template<typename... Args>
        [[nodiscard]]
        constexpr auto construct_node(Args&&... args) -> node* {
            node* const created = node_ator_traits::allocate(this->alloc, 1);
            try {
                node_ator_traits::construct(
                    this->alloc,
                    created,
                    std::in_place,
                    std::forward<Args>(args)...
                );
            } catch (...) {
                // Deallocate the memory on the heap that was reserved for
                // the node.
                node_ator_traits::deallocate(this->alloc, created, 1);
                throw;
            }
            return created;
        }

        constexpr void destroy_node(node_base* const x) noexcept {
            node* const target = static_cast<node*>(x);
            node_ator_traits::destroy(this->alloc, target);
            node_ator_traits::deallocate(this->alloc, target, 1);
        }

        // Destroys `top` and everything below it, without recursion, so even
        // a tree that's one long chain doesn't run out of stack.
        constexpr void destroy_subtree(node_base* const top) noexcept {
            node_base* current = top;
            while (current != nullptr) {
                if (current->left != nullptr) {
                    current = current->left;
                } else if (current->right != nullptr) {
                    current = current->right;
                } else {
                    // A leaf: unlink it from its parent, free it, and go back
                    // up. `top` itself has no parent to go back to.
                    node_base* const parent =
                        current == top ? nullptr : current->parent;
                    if (parent != nullptr) {
                        if (current == parent->left) {
                            parent->left = nullptr;
                        } else {
                            parent->right = nullptr;
                        }
                    }

                    this->destroy_node(current);
                    current = parent;
                }
            }
        }

        // Builds a copy of the subtree under `source` with the same shape,
        // making each node with `make(source_node)`. Nothing is compared,
        // and nothing recurses. If `make` throws, every node made so far is
        // freed. The copy's root has no parent yet.
        template<typename Make>
        [[nodiscard]]
        constexpr auto clone_subtree(
            node_base* const source,
            Make make
        ) -> node_base* {
            if (source == nullptr) {
                return nullptr;
            }

            node_base* const copy = make(source);
            try {
                node_base* from = source;
                node_base* to = copy;
                while (true) {
                    if (from->left != nullptr && to->left == nullptr) {
                        node_base* const child = make(from->left);
                        child->parent = to;
                        to->left = child;
                        from = from->left;
                        to = child;
                    } else if (
                        from->right != nullptr && to->right == nullptr
                    ) {
                        node_base* const child = make(from->right);
                        child->parent = to;
                        to->right = child;
                        from = from->right;
                        to = child;
                    } else if (from == source) {
                        break;
                    } else {
                        from = from->parent;
                        to = to->parent;
                    }
                }
            } catch (...) {
                this->destroy_subtree(copy);
                throw;
            }

            return copy;
        }

        // Copies every element of `other` into nodes of this tree's own, in
        // the same shape. This tree must hold no nodes.
        constexpr void copy_nodes(const btree& other) {
            node_base* const copy = this->clone_subtree(
                other.root,
                [this](const node_base* const from) -> node_base* {
                    return this->construct_node(btree::value_of(from));
                }
            );

            if (copy != nullptr) {
                this->install(
                    copy,
                    node_base::leftmost(copy),
                    node_base::rightmost(copy)
                );
            }
            this->sz = other.sz;
        }

        // Moves every element of `other` into nodes of this tree's own, in
        // the same shape, then empties `other`. This tree must hold no
        // nodes. Used when the allocators differ, so nodes can't be shared.
        constexpr void move_nodes(btree& other) {
            node_base* const copy = this->clone_subtree(
                other.root,
                [this](node_base* const from) -> node_base* {
                    return this->construct_node(
                        std::move(static_cast<node*>(from)->value)
                    );
                }
            );

            if (copy != nullptr) {
                this->install(
                    copy,
                    node_base::leftmost(copy),
                    node_base::rightmost(copy)
                );
            }
            this->sz = other.sz;
            other.clear();
        }

        [[nodiscard]]
        constexpr auto insert_node(
            node* const target
        ) noexcept(
            std::is_nothrow_invocable_v<
                compare_type&,
                const_reference,
                const_reference
            >
        ) -> std::pair<node*, bool> {
            // Ensure `target` is detached.
            target->parent = target->left = target->right = nullptr;

            // Track whether we only ever went left/right; if so, `target`
            // becomes the new minimum/maximum.
            bool is_new_min = true;
            bool is_new_max = true;

            node_base* parent = nullptr;
            node_base** pos = &this->root;
            while (*pos != nullptr) {
                parent = *pos;

                if (this->cmp(target->value, btree::value_of(*pos))) {
                    // Case 1: `target`'s value is less than `*pos`'s value.
                    // Visit the left subtree.
                    pos = &(*pos)->left;
                    is_new_max = false;
                } else if (this->cmp(btree::value_of(*pos), target->value)) {
                    // Case 2: `target`'s value is greater than `*pos`'s
                    // value. Visit the right subtree.
                    pos = &(*pos)->right;
                    is_new_min = false;
                } else {
                    // Case 3: `target`'s value equals `*pos`'s value.
                    // Return false (`target` wasn't inserted).
                    return std::make_pair(static_cast<node*>(*pos), false);
                }
            }

            // Only link `target` in once nothing can throw.
            target->parent = parent;
            *pos = target;
            if (is_new_min) {
                this->min_node = target;
            }
            if (is_new_max) {
                this->max_node = target;
            }
            ++this->sz;
            return std::make_pair(target, true);
        }

        // Links `target` in as the left or right child of `parent`, which
        // must have no child on that side yet. A null `parent` means the
        // tree is empty and `target` becomes the root. Keeps the cached
        // minimum, maximum, and size up to date.
        constexpr void attach_node(
            node_base* const target,
            node_base* const parent,
            const bool as_left
        ) noexcept {
            target->left = target->right = nullptr;

            target->parent = parent;
            if (parent == nullptr) {
                this->root = target;
                this->min_node = this->max_node = target;
            } else if (as_left) {
                parent->left = target;
                if (parent == this->min_node) {
                    this->min_node = target;
                }
            } else {
                parent->right = target;
                if (parent == this->max_node) {
                    this->max_node = target;
                }
            }

            ++this->sz;
        }

        // Inserts `target`, using `hint` to skip the search from the root
        // when `target` belongs right next to it. Returns `target` if it was
        // inserted, or the node that already holds an equivalent value.
        [[nodiscard]]
        constexpr auto insert_node_at_hint(
            node_base* const hint,
            node* const target
        ) -> node* {
            const value_type& value = target->value;

            if (hint == nullptr) {
                // The hint is `end()`, so `target` belongs there if it comes
                // after the current maximum.
                if (
                    this->root != nullptr &&
                    this->cmp(btree::value_of(this->max_node), value)
                ) {
                    this->attach_node(target, this->max_node, false);
                    return target;
                }
            } else if (this->cmp(value, btree::value_of(hint))) {
                // `target` comes before `hint`. If it also comes after the
                // element before `hint`, it belongs between the two.
                node_base* const before = hint == this->min_node
                    ? nullptr
                    : node_base::inorder_predecessor(hint);
                if (
                    before == nullptr ||
                    this->cmp(btree::value_of(before), value)
                ) {
                    // Of two neighbors in a binary search tree, at least
                    // one has a free slot facing the other.
                    if (hint->left == nullptr) {
                        this->attach_node(target, hint, true);
                    } else {
                        this->attach_node(target, before, false);
                    }
                    return target;
                }
            } else if (this->cmp(btree::value_of(hint), value)) {
                // `target` comes after `hint`. If it also comes before the
                // element after `hint`, it belongs between the two.
                node_base* const after = hint == this->max_node
                    ? nullptr
                    : node_base::inorder_successor(hint);
                if (
                    after == nullptr ||
                    this->cmp(value, btree::value_of(after))
                ) {
                    if (hint->right == nullptr) {
                        this->attach_node(target, hint, false);
                    } else {
                        this->attach_node(target, after, true);
                    }
                    return target;
                }
            } else {
                // `hint` already holds an equivalent value.
                return static_cast<node*>(hint);
            }

            // The hint wasn't next to where `target` belongs, so search
            // from the root like `emplace()` does.
            return this->insert_node(target).first;
        }

        constexpr void transplant_node(
            node_base* const pos,
            node_base* const child
        ) noexcept {
            if (pos == this->root) {
                this->root = child;
            } else if (pos == pos->parent->left) {
                pos->parent->left = child;
            } else {
                pos->parent->right = child;
            }

            if (child != nullptr) {
                child->parent = pos->parent;
            }
        }

        [[nodiscard]]
        constexpr auto extract_node(
            node_base* const target
        ) noexcept -> node* {
            // Update the cached min/max before the tree is restructured.
            // Stepping off either end gives null, which is what an empty
            // tree's min and max are.
            if (target == this->min_node) {
                this->min_node = node_base::inorder_successor(target);
            }
            if (target == this->max_node) {
                this->max_node = node_base::inorder_predecessor(target);
            }

            if (target->left == nullptr) {
                this->transplant_node(target, target->right);
            } else if (target->right == nullptr) {
                this->transplant_node(target, target->left);
            } else {
                node_base* const successor =
                    node_base::leftmost(target->right);

                if (target != successor->parent) {
                    this->transplant_node(successor, successor->right);
                    successor->right = target->right;
                    successor->right->parent = successor;
                }

                this->transplant_node(target, successor);
                successor->left = target->left;
                successor->left->parent = successor;
            }

            target->parent = target->left = target->right = nullptr;
            --this->sz;
            return static_cast<node*>(target);
        }

        constexpr auto erase_node(
            node_base* const target
        ) noexcept -> node_base* {
            node_base* const next = node_base::inorder_successor(target);
            this->destroy_node(this->extract_node(target));
            return next;
        }

        // Returns the node equivalent to `key`, or null if there isn't one.
        template<typename K>
        [[nodiscard]]
        constexpr auto find_node(const K& key) const -> node_base* {
            node_base* current = this->root;
            while (current != nullptr) {
                if (this->cmp(key, btree::value_of(current))) {
                    current = current->left;
                } else if (this->cmp(btree::value_of(current), key)) {
                    current = current->right;
                } else {
                    return current;
                }
            }

            return nullptr;
        }

        // Returns the first node whose value is not less than `key`, or null
        // if there isn't one. Walks down from the root once: each
        // node that qualifies is remembered before looking left for an
        // earlier one, and each node that doesn't sends the search right.
        template<typename K>
        [[nodiscard]]
        constexpr auto lower_bound_node(const K& key) const -> node_base* {
            node_base* current = this->root;
            node_base* result = nullptr;
            while (current != nullptr) {
                if (!this->cmp(btree::value_of(current), key)) {
                    result = current;
                    current = current->left;
                } else {
                    current = current->right;
                }
            }

            return result;
        }

        // Returns the first node whose value is greater than `key`, or null
        // if there isn't one. Walks down the same way as
        // `lower_bound_node()`, but a node equivalent to `key` doesn't
        // qualify.
        template<typename K>
        [[nodiscard]]
        constexpr auto upper_bound_node(const K& key) const -> node_base* {
            node_base* current = this->root;
            node_base* result = nullptr;
            while (current != nullptr) {
                if (this->cmp(key, btree::value_of(current))) {
                    result = current;
                    current = current->left;
                } else {
                    current = current->right;
                }
            }

            return result;
        }

        // Returns the first node not less than `key` and the first node
        // greater than it. With an element's own type there's at most one
        // equivalent element, so one walk down the tree finds both.
        [[nodiscard]]
        constexpr auto equal_range_node(
            const key_type& key
        ) const -> std::pair<node_base*, node_base*> {
            node_base* const first = this->lower_bound_node(key);
            if (
                first != nullptr &&
                !this->cmp(key, btree::value_of(first))
            ) {
                return {first, node_base::inorder_successor(first)};
            }
            return {first, first};
        }

        // Another type may be equivalent to several elements, so both ends
        // are searched for.
        template<typename K>
        [[nodiscard]]
        constexpr auto equal_range_node(
            const K& key
        ) const -> std::pair<node_base*, node_base*> {
            return {this->lower_bound_node(key), this->upper_bound_node(key)};
        }

        // Finds a node equivalent to a value of another type. That value
        // may be equivalent to several elements, so this finds the first.
        template<typename K>
        [[nodiscard]]
        constexpr auto find_first_node(const K& key) const -> node_base* {
            node_base* const first = this->lower_bound_node(key);
            if (
                first == nullptr ||
                this->cmp(key, btree::value_of(first))
            ) {
                return nullptr;
            }
            return first;
        }

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr btree() : btree(compare_type()) {}

        explicit constexpr btree(
            const compare_type& comp,
            const allocator_type& alloc = allocator_type()
        ) : root(nullptr),
            min_node(nullptr),
            max_node(nullptr),
            sz(0),
            alloc(alloc),
            cmp(comp) {}

        explicit constexpr btree(
            const allocator_type& alloc
        ) : btree(compare_type(), alloc) {}

        template<std::input_iterator InputIt>
        constexpr btree(
            const InputIt first,
            const InputIt last,
            const compare_type& comp = compare_type(),
            const allocator_type& alloc = allocator_type()
        ) : btree(comp, alloc) {
            this->insert(first, last);
        }

        template<std::input_iterator InputIt>
        constexpr btree(
            const InputIt first,
            const InputIt last,
            const allocator_type& alloc
        ) : btree(first, last, compare_type(), alloc) {}

        constexpr btree(
            const std::initializer_list<value_type> values,
            const compare_type& comp = compare_type(),
            const allocator_type& alloc = allocator_type()
        ) : btree(values.begin(), values.end(), comp, alloc) {}

        constexpr btree(
            const std::initializer_list<value_type> values,
            const allocator_type& alloc
        ) : btree(values.begin(), values.end(), compare_type(), alloc) {}

        template<std::ranges::input_range R> requires(
            std::convertible_to<std::ranges::range_reference_t<R>, value_type>
        )
        constexpr btree(
            std::from_range_t,
            R&& rg,
            const compare_type& comp = compare_type(),
            const allocator_type& alloc = allocator_type()
        ) : btree(comp, alloc) {
            this->insert_range(std::forward<R>(rg));
        }

        template<std::ranges::input_range R> requires(
            std::convertible_to<std::ranges::range_reference_t<R>, value_type>
        )
        constexpr btree(
            std::from_range_t,
            R&& rg,
            const allocator_type& alloc
        ) : btree(
                std::from_range,
                std::forward<R>(rg),
                compare_type(),
                alloc
        ) {}

        constexpr btree(
            const btree& other
        ) : btree(
            other,
            ator_traits::select_on_container_copy_construction(
                other.get_allocator()
            )
        ) {}

        // The comparator is copied rather than moved, so `other` is left
        // with a working one and can still be used.
        constexpr btree(
            btree&& other
        ) noexcept(
            std::is_nothrow_copy_constructible_v<compare_type>
        ) : root(nullptr),
            min_node(nullptr),
            max_node(nullptr),
            sz(0),
            alloc(std::move(other.alloc)),
            cmp(other.cmp) {
            this->take_nodes(other);
        }

        constexpr btree(
            const btree& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : btree(other.cmp, alloc) {
            this->copy_nodes(other);
        }

        constexpr btree(
            btree&& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : btree(other.cmp, alloc) {
            if (
                ator_traits::is_always_equal::value ||
                this->alloc == other.alloc
            ) {
                this->take_nodes(other);
            } else {
                this->move_nodes(other);
            }
        }

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~btree() noexcept { this->clear(); }

        // ── Overloaded Operators ────────────────────────────────────────────
        constexpr auto operator=(const btree& other) -> btree& {
            // Protect against self-assignment.
            if (this == std::addressof(other)) [[unlikely]] {
                return *this;
            }

            // Free all nodes owned by `*this`, with the allocator that made
            // them.
            this->clear();

            if constexpr (
                ator_traits::propagate_on_container_copy_assignment::value
            ) {
                this->alloc = other.alloc;
            }

            this->cmp = other.cmp;
            this->copy_nodes(other);

            return *this;
        }

        constexpr auto operator=(btree&& other) noexcept(
            ator_traits::is_always_equal::value &&
            std::is_nothrow_move_assignable_v<compare_type>
        ) -> btree& {
            // Protect against self-moving.
            if (this == std::addressof(other)) [[unlikely]] {
                return *this;
            }

            // Free all nodes owned by `*this`, with the allocator that made
            // them.
            this->clear();

            this->cmp = std::move(other.cmp);

            if constexpr (
                ator_traits::propagate_on_container_move_assignment::value
            ) {
                this->alloc = std::move(other.alloc);
            }

            if (
                ator_traits::propagate_on_container_move_assignment::value ||
                ator_traits::is_always_equal::value ||
                this->alloc == other.alloc
            ) {
                this->take_nodes(other);
            } else {
                this->move_nodes(other);
            }

            return *this;
        }

        constexpr auto operator=(
            const std::initializer_list<value_type> values
        ) -> btree& {
            // Free all nodes owned by `*this`.
            this->clear();

            // Construct a node for each value in `values`
            // and insert the node into '*this'.
            this->insert(values);

            return *this;
        }

        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto get_allocator() const noexcept -> allocator_type {
            return allocator_type(this->alloc);
        }

        [[nodiscard]]
        constexpr auto size() const noexcept -> size_type { return this->sz; }

        [[nodiscard]]
        constexpr auto max_size() const noexcept -> size_type {
             return std::min<size_type>(
                node_ator_traits::max_size(this->alloc),
                static_cast<size_type>(
                    std::numeric_limits<difference_type>::max()
                )
            );
        }

        [[nodiscard]]
        constexpr auto empty() const noexcept -> bool {
            return this->root == nullptr;
        }

        template<typename... Args>
        constexpr auto emplace(Args&&... args) -> std::pair<iterator, bool> {
            node* const created = this->construct_node(
                std::forward<Args>(args)...
            );

            std::pair<node*, bool> result;
            try {
                result = this->insert_node(created);
            } catch (...) {
                this->destroy_node(created);
                throw;
            }

            if (!result.second) {
                this->destroy_node(created);
            }

            return {this->make_iterator(result.first), result.second};
        }

        template<typename... Args>
        constexpr auto emplace_hint(
            const_iterator hint,
            Args&&... args
        ) -> iterator {
            node* const created = this->construct_node(
                std::forward<Args>(args)...
            );

            node* position;
            try {
                position = this->insert_node_at_hint(hint.current, created);
            } catch (...) {
                this->destroy_node(created);
                throw;
            }

            if (position != created) {
                // An equivalent element was already in the tree.
                this->destroy_node(created);
            }

            return this->make_iterator(position);
        }

        constexpr auto insert(
            const_reference value
        ) -> std::pair<iterator, bool> {
            return this->emplace(value);
        }

        constexpr auto insert(
            value_type&& value
        ) -> std::pair<iterator, bool> {
            return this->emplace(std::move(value));
        }

        constexpr auto insert(
            const_iterator pos,
            const_reference value
        ) -> iterator {
            return this->emplace_hint(pos, value);
        }

        constexpr auto insert(
            const_iterator pos,
            value_type&& value
        ) -> iterator {
            return this->emplace_hint(pos, std::move(value));
        }

        // Each element is offered at the end first, so input that's already
        // sorted goes in with one comparison per element, as with
        // `std::set`.
        template<std::input_iterator InputIt>
        constexpr void insert(InputIt first, const InputIt last) {
            for (; first != last; ++first) {
                static_cast<void>(this->emplace_hint(this->cend(), *first));
            }
        }

        constexpr void insert(
            const std::initializer_list<value_type> values
        ) {
            this->insert(values.begin(), values.end());
        }

        constexpr auto insert(
            node_type&& node_handle
        ) -> insert_return_type {
            // An empty handle has nothing to insert.
            if (node_handle.empty()) {
                return {
                    .position = this->end(),
                    .inserted = false,
                    .node = node_type()
                };
            }

            // Link the handle's node in directly; no new node is made. If
            // the comparator throws, the handle still owns its node.
            const auto [position, inserted] = this->insert_node(
                node_handle.ptr
            );

            if (inserted) {
                static_cast<void>(node_handle.release());
                return {
                    .position = this->make_iterator(position),
                    .inserted = true,
                    .node = node_type()
                };
            }

            // An equivalent element is already in the tree, so the node is
            // handed back.
            return {
                .position = this->make_iterator(position),
                .inserted = false,
                .node = std::move(node_handle)
            };
        }

        constexpr auto insert(
            const_iterator pos,
            node_type&& node_handle
        ) -> iterator {
            // An empty handle has nothing to insert.
            if (node_handle.empty()) {
                return this->end();
            }

            node* const target = node_handle.ptr;
            node* const position = this->insert_node_at_hint(
                pos.current,
                target
            );

            // If an equivalent element was already there, the handle keeps
            // its node.
            if (position == target) {
                static_cast<void>(node_handle.release());
            }

            return this->make_iterator(position);
        }

        template<std::ranges::input_range R> requires(
            std::convertible_to<std::ranges::range_reference_t<R>, value_type>
        )
        constexpr void insert_range(R&& rg) {
            for (auto&& value : rg) {
                static_cast<void>(
                    this->emplace_hint(
                        this->cend(),
                        std::forward<decltype(value)>(value)
                    )
                );
            }
        }

        constexpr auto erase(iterator pos) -> iterator requires(
            !std::same_as<iterator, const_iterator>
        ) {
            return this->erase(const_iterator(pos));
        }

        constexpr auto erase(const_iterator pos) -> iterator {
            return this->make_iterator(this->erase_node(pos.current));
        }

        constexpr auto erase(
            const_iterator first,
            const_iterator last
        ) -> iterator {
            if (first == this->cbegin() && last == this->cend()) {
                this->clear();
                return this->end();
            }

            node_base* current = first.current;
            while (current != last.current) {
                current = this->erase_node(current);
            }
            return this->make_iterator(current);
        }

        // Erases the element equivalent to `key`, if there is one, and
        // returns how many were erased (0 or 1).
        constexpr auto erase(const key_type& key) -> size_type {
            node_base* const found = this->find_node(key);
            if (found == nullptr) {
                return 0;
            }

            this->erase_node(found);
            return 1;
        }

        // Erases every element equivalent to `key`, which can be any type
        // the comparator accepts, and returns how many were erased.
        template<typename K> requires(
            detail::btree::transparent<compare_type> &&
            !std::is_convertible_v<K&&, iterator> &&
            !std::is_convertible_v<K&&, const_iterator>
        )
        constexpr auto erase(K&& key) -> size_type {
            const auto [first, last] = this->equal_range_node(key);
            size_type count = 0;
            for (
                node_base* current = first;
                current != last;
                current = this->erase_node(current)
            ) {
                ++count;
            }
            return count;
        }

        constexpr auto begin() noexcept -> iterator {
            return this->make_iterator(this->min_node);
        }

        [[nodiscard]]
        constexpr auto begin() const noexcept -> const_iterator {
            return this->make_const_iterator(this->min_node);
        }

        [[nodiscard]]
        constexpr auto cbegin() const noexcept -> const_iterator {
            return this->make_const_iterator(this->min_node);
        }

        constexpr auto rbegin() noexcept -> reverse_iterator {
            return reverse_iterator(this->end());
        }

        [[nodiscard]]
        constexpr auto rbegin() const noexcept -> const_reverse_iterator {
            return const_reverse_iterator(this->cend());
        }

        [[nodiscard]]
        constexpr auto crbegin() const noexcept -> const_reverse_iterator {
            return const_reverse_iterator(this->cend());
        }

        constexpr auto end() noexcept -> iterator {
            return this->make_iterator(nullptr);
        }

        [[nodiscard]]
        constexpr auto end() const noexcept -> const_iterator {
            return this->make_const_iterator(nullptr);
        }

        [[nodiscard]]
        constexpr auto cend() const noexcept -> const_iterator {
            return this->make_const_iterator(nullptr);
        }

        constexpr auto rend() noexcept -> reverse_iterator {
            return reverse_iterator(this->begin());
        }

        [[nodiscard]]
        constexpr auto rend() const noexcept -> const_reverse_iterator {
            return const_reverse_iterator(this->begin());
        }

        [[nodiscard]]
        constexpr auto crend() const noexcept -> const_reverse_iterator {
            return const_reverse_iterator(this->begin());
        }

        constexpr void clear() noexcept {
            this->destroy_subtree(this->root);
            this->reset_links();
            this->sz = 0;
        }

        constexpr void swap(btree& other) noexcept(
            ator_traits::is_always_equal::value &&
            std::is_nothrow_swappable_v<compare_type>
        ) {
            // Do nothing if `this` and `&other` point to the same instance.
            if (this == std::addressof(other)) [[unlikely]] {
                return;
            }

            // The comparators go first: if swapping them throws, the nodes
            // haven't moved yet.
            using std::swap;
            swap(this->cmp, other.cmp);

            // No node points back at its tree, so the links can simply be
            // swapped.
            swap(this->root, other.root);
            swap(this->min_node, other.min_node);
            swap(this->max_node, other.max_node);
            swap(this->sz, other.sz);

            if constexpr (
                ator_traits::propagate_on_container_swap::value
            ) {
                swap(this->alloc, other.alloc);
            }
        }

        constexpr auto extract(const_iterator position) -> node_type {
            return node_type(
                this->extract_node(position.current),
                this->alloc
            );
        }

        // Takes out the element equivalent to `key`, or gives back an empty
        // handle if there isn't one.
        constexpr auto extract(const key_type& key) -> node_type {
            node_base* const found = this->find_node(key);
            if (found == nullptr) {
                return node_type();
            }
            return this->extract(this->make_const_iterator(found));
        }

        // Takes out the first element equivalent to `key`, which can be any
        // type the comparator accepts.
        template<typename K> requires(
            detail::btree::transparent<compare_type> &&
            !std::is_convertible_v<K&&, iterator> &&
            !std::is_convertible_v<K&&, const_iterator>
        )
        constexpr auto extract(K&& key) -> node_type {
            node_base* const found = this->find_first_node(key);
            if (found == nullptr) {
                return node_type();
            }
            return this->extract(this->make_const_iterator(found));
        }

        // Moves across every element of `source` this tree doesn't already
        // hold an equivalent of. `source` can order its elements its own
        // way, since the nodes are shared.
        template<typename C2>
        constexpr void merge(btree<value_type, C2, allocator_type>& source) {
            if constexpr (std::same_as<C2, compare_type>) {
                if (this == std::addressof(source)) [[unlikely]] {
                    return;
                }
            }

            node_base* current = source.min_node;
            while (current != nullptr) {
                // Find the next node first: `extract_node()` relinks
                // `source`, but never moves or frees any other node.
                node_base* const next =
                    node_base::inorder_successor(current);

                // Find where `current` belongs here before unlinking it, so
                // an element with an equivalent value stays in `source`.
                const value_type& value = btree::value_of(current);
                node_base* parent = nullptr;
                bool as_left = false;
                bool duplicate = false;
                for (
                    node_base* visited = this->root;
                    visited != nullptr;
                ) {
                    parent = visited;
                    if (this->cmp(value, btree::value_of(visited))) {
                        as_left = true;
                        visited = visited->left;
                    } else if (this->cmp(btree::value_of(visited), value)) {
                        as_left = false;
                        visited = visited->right;
                    } else {
                        duplicate = true;
                        break;
                    }
                }

                if (!duplicate) {
                    this->attach_node(
                        source.extract_node(current),
                        parent,
                        as_left
                    );
                }

                current = next;
            }
        }

        template<typename C2>
        constexpr void merge(btree<value_type, C2, allocator_type>&& source) {
            this->merge(source);
        }

        [[nodiscard]]
        constexpr auto find(const key_type& key) -> iterator {
            return this->make_iterator(this->find_node(key));
        }

        [[nodiscard]]
        constexpr auto find(const key_type& key) const -> const_iterator {
            return this->make_const_iterator(this->find_node(key));
        }

        template<typename K> requires detail::btree::transparent<compare_type>
        [[nodiscard]]
        constexpr auto find(const K& key) -> iterator {
            return this->make_iterator(this->find_first_node(key));
        }

        template<typename K> requires detail::btree::transparent<compare_type>
        [[nodiscard]]
        constexpr auto find(const K& key) const -> const_iterator {
            return this->make_const_iterator(this->find_first_node(key));
        }

        [[nodiscard]]
        constexpr auto count(const key_type& key) const -> size_type {
            return this->contains(key) ? 1 : 0;
        }

        template<typename K> requires detail::btree::transparent<compare_type>
        [[nodiscard]]
        constexpr auto count(const K& key) const -> size_type {
            const auto [first, last] = this->equal_range_node(key);
            return static_cast<size_type>(
                std::distance(
                    this->make_const_iterator(first),
                    this->make_const_iterator(last)
                )
            );
        }

        [[nodiscard]]
        constexpr auto contains(const key_type& key) const -> bool {
            // Follow the one path down from the root that `key` would take
            // if it were inserted.
            return this->find_node(key) != nullptr;
        }

        template<typename K> requires detail::btree::transparent<compare_type>
        [[nodiscard]]
        constexpr auto contains(const K& key) const -> bool {
            return this->find_first_node(key) != nullptr;
        }

        [[nodiscard]]
        constexpr auto lower_bound(const key_type& key) -> iterator {
            return this->make_iterator(this->lower_bound_node(key));
        }

        [[nodiscard]]
        constexpr auto lower_bound(
            const key_type& key
        ) const -> const_iterator {
            return this->make_const_iterator(this->lower_bound_node(key));
        }

        template<typename K> requires detail::btree::transparent<compare_type>
        [[nodiscard]]
        constexpr auto lower_bound(const K& key) -> iterator {
            return this->make_iterator(this->lower_bound_node(key));
        }

        template<typename K> requires detail::btree::transparent<compare_type>
        [[nodiscard]]
        constexpr auto lower_bound(const K& key) const -> const_iterator {
            return this->make_const_iterator(this->lower_bound_node(key));
        }

        [[nodiscard]]
        constexpr auto upper_bound(const key_type& key) -> iterator {
            return this->make_iterator(this->upper_bound_node(key));
        }

        [[nodiscard]]
        constexpr auto upper_bound(
            const key_type& key
        ) const -> const_iterator {
            return this->make_const_iterator(this->upper_bound_node(key));
        }

        template<typename K> requires detail::btree::transparent<compare_type>
        [[nodiscard]]
        constexpr auto upper_bound(const K& key) -> iterator {
            return this->make_iterator(this->upper_bound_node(key));
        }

        template<typename K> requires detail::btree::transparent<compare_type>
        [[nodiscard]]
        constexpr auto upper_bound(const K& key) const -> const_iterator {
            return this->make_const_iterator(this->upper_bound_node(key));
        }

        [[nodiscard]]
        constexpr auto equal_range(
            const key_type& key
        ) -> std::pair<iterator, iterator> {
            const auto [first, last] = this->equal_range_node(key);
            return {this->make_iterator(first), this->make_iterator(last)};
        }

        [[nodiscard]]
        constexpr auto equal_range(
            const key_type& key
        ) const -> std::pair<const_iterator, const_iterator> {
            const auto [first, last] = this->equal_range_node(key);
            return {
                this->make_const_iterator(first),
                this->make_const_iterator(last)
            };
        }

        template<typename K> requires detail::btree::transparent<compare_type>
        [[nodiscard]]
        constexpr auto equal_range(
            const K& key
        ) -> std::pair<iterator, iterator> {
            const auto [first, last] = this->equal_range_node(key);
            return {this->make_iterator(first), this->make_iterator(last)};
        }

        template<typename K> requires detail::btree::transparent<compare_type>
        [[nodiscard]]
        constexpr auto equal_range(
            const K& key
        ) const -> std::pair<const_iterator, const_iterator> {
            const auto [first, last] = this->equal_range_node(key);
            return {
                this->make_const_iterator(first),
                this->make_const_iterator(last)
            };
        }

        [[nodiscard]]
        constexpr auto key_comp() const -> key_compare { return this->cmp; }

        [[nodiscard]]
        constexpr auto value_comp() const -> value_compare {
            return this->cmp;
        }

        [[nodiscard]]
        constexpr auto comp() const -> compare_type { return this->cmp; }

        [[nodiscard]]
        constexpr auto minimum() const noexcept -> std::optional<
            std::reference_wrapper<const value_type>
        > {
            if (this->root == nullptr) {
                return std::nullopt;
            }
            return std::cref(btree::value_of(this->min_node));
        }

        [[nodiscard]]
        constexpr auto maximum() const noexcept -> std::optional<
            std::reference_wrapper<const value_type>
        > {
            if (this->root == nullptr) {
                return std::nullopt;
            }
            return std::cref(btree::value_of(this->max_node));
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    template<
        std::input_iterator InputIt,
        typename Comp = std::less<std::iter_value_t<InputIt>>,
        typename Alloc = std::allocator<std::iter_value_t<InputIt>>
    > requires(
        !detail::btree::allocator_like<Comp> &&
        detail::btree::allocator_like<Alloc>
    )
    btree(
        InputIt,
        InputIt,
        Comp = Comp(),
        Alloc = Alloc()
    ) -> btree<std::iter_value_t<InputIt>, Comp, Alloc>;

    template<
        typename T,
        typename Comp = std::less<T>,
        typename Alloc = std::allocator<T>
    > requires(
        !detail::btree::allocator_like<Comp> &&
        detail::btree::allocator_like<Alloc>
    )
    btree(
        std::initializer_list<T>,
        Comp = Comp(),
        Alloc = Alloc()
    ) -> btree<T, Comp, Alloc>;

    template<
        std::input_iterator InputIt,
        typename Alloc
    > requires detail::btree::allocator_like<Alloc>
    btree(
        InputIt,
        InputIt,
        Alloc
    ) -> btree<
        std::iter_value_t<InputIt>,
        std::less<std::iter_value_t<InputIt>>,
        Alloc
    >;

    template<typename T, typename Alloc>
        requires detail::btree::allocator_like<Alloc>
    btree(std::initializer_list<T>, Alloc) -> btree<T, std::less<T>, Alloc>;

    template<
        std::ranges::input_range R,
        typename Comp = std::less<std::ranges::range_value_t<R>>,
        typename Alloc = std::allocator<std::ranges::range_value_t<R>>
    > requires(
        !detail::btree::allocator_like<Comp> &&
        detail::btree::allocator_like<Alloc>
    )
    btree(
        std::from_range_t,
        R&&,
        Comp = Comp(),
        Alloc = Alloc()
    ) -> btree<std::ranges::range_value_t<R>, Comp, Alloc>;

    template<
        std::ranges::input_range R,
        typename Alloc
    > requires detail::btree::allocator_like<Alloc>
    btree(
        std::from_range_t,
        R&&,
        Alloc
    ) -> btree<
        std::ranges::range_value_t<R>,
        std::less<std::ranges::range_value_t<R>>,
        Alloc
    >;

    // ── Operators ───────────────────────────────────────────────────────────
    template<typename T, typename Compare, typename Allocator>
    [[nodiscard]]
    constexpr auto operator==(
        const btree<T, Compare, Allocator>& lhs,
        const btree<T, Compare, Allocator>& rhs
    ) -> bool {
        return lhs.size() == rhs.size() &&
        std::equal(lhs.begin(), lhs.end(), rhs.begin());
    }

    // Orders the elements with `<=>` when they have it, and otherwise with
    // `<`, as `std::set` does. Trees whose elements can't be ordered can't
    // be either.
    template<typename T, typename Compare, typename Allocator>
    [[nodiscard]]
    constexpr auto operator<=>(
        const btree<T, Compare, Allocator>& lhs,
        const btree<T, Compare, Allocator>& rhs
    ) -> detail::btree::synth_three_way_result<T> {
        return std::lexicographical_compare_three_way(
            lhs.begin(),
            lhs.end(),
            rhs.begin(),
            rhs.end(),
            detail::btree::synth_three_way_fn()
        );
    }

    // ── Functions ───────────────────────────────────────────────────────────
    template<typename T, typename Comp, typename Alloc>
    constexpr void swap(
        btree<T, Comp, Alloc>& lhs,
        btree<T, Comp, Alloc>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }

    // Erases the element equivalent to `value`, by the tree's comparator,
    // and returns how many were erased. With a transparent comparator,
    // `value` can be any type it accepts, and every equivalent element is
    // erased.
    template<typename T, typename Comp, typename Alloc, typename U = T>
    constexpr auto erase(
        btree<T, Comp, Alloc>& tree,
        const U& value
    ) -> btree<T, Comp, Alloc>::size_type {
        return tree.erase(value);
    }

    // Erases every element `pred` returns `true` for, and returns how many
    // were erased.
    template<typename T, typename Comp, typename Alloc, typename Pred>
    constexpr auto erase_if(
        btree<T, Comp, Alloc>& tree,
        Pred pred
    ) -> btree<T, Comp, Alloc>::size_type {
        const auto original_size = tree.size();
        for (auto it = tree.begin(), last = tree.end(); it != last;) {
            if (pred(*it)) {
                it = tree.erase(it);
            } else {
                ++it;
            }
        }
        return original_size - tree.size();
    }
} // namespace collections

#endif // #ifndef COLLECTIONS_BTREE_HPP
