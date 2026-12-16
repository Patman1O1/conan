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
#include "collections/detail/btree/const_iterator.hpp"
#include "collections/detail/btree/iterator.hpp"
#include "collections/detail/btree/insert_return_type.hpp"
#include "collections/detail/btree/node.hpp"
#include "collections/detail/btree/node_handle.hpp"

namespace collections {
    // ── Forward Declarations ────────────────────────────────────────────────
    template<typename T, typename Compare, typename Allocator>
    class btree;

    namespace btree_detail {
        // ── `struct node_base` ──────────────────────────────────────────────
        // The links every node in a tree has. A tree's header is a bare
        // `node_base` that sits one past the largest element: it's what
        // `end()` points at. Its `left` is the smallest element and its
        // `right` the largest (or the header itself when the tree is
        // empty), and its `parent` is always null. Every node in a tree has
        // a parent (the root's is the header), so a null `parent` is how
        // the header is told apart.
        struct node_base {
            // ── Fields ──────────────────────────────────────────────────────
            node_base* parent = nullptr;

            node_base* left = nullptr;

            node_base* right = nullptr;
        };

        // ── `struct node` ───────────────────────────────────────────────────
        // A node that holds an element. It depends only on the element
        // type, so trees that differ only by comparator share it, and can
        // pass nodes between each other.
        template<typename T>
        struct node : node_base {
            // ── Fields ──────────────────────────────────────────────────────
            T value;

            // ── Constructors ────────────────────────────────────────────────
            template<typename... Args>
            explicit constexpr node(
                const std::in_place_t,
                Args&&... args
            ) : node_base(), value(std::forward<Args>(args)...) {}
        };

        // ── Functions ───────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto is_header(const node_base* const x) noexcept -> bool {
            return x->parent == nullptr;
        }

        [[nodiscard]]
        constexpr auto leftmost(node_base* x) noexcept -> node_base* {
            while (x->left != nullptr) {
                x = x->left;
            }
            return x;
        }

        [[nodiscard]]
        constexpr auto rightmost(node_base* x) noexcept -> node_base* {
            while (x->right != nullptr) {
                x = x->right;
            }
            return x;
        }

        // Returns the node after `x` in order, or the header if `x` is the
        // largest element.
        [[nodiscard]]
        constexpr auto increment(node_base* x) noexcept -> node_base* {
            // Case 1: `x` has a right subtree.
            // The next node is the leftmost node in it.
            if (x->right != nullptr) {
                return leftmost(x->right);
            }

            // Case 2: `x` has no right subtree.
            // Climb until `x` is a left child; its parent is next. Running
            // into the header means `x` was the largest element.
            node_base* parent = x->parent;
            while (!is_header(parent) && x == parent->right) {
                x = parent;
                parent = parent->parent;
            }
            return parent;
        }

        // Returns the node before `x` in order. The header steps back to
        // the largest element.
        [[nodiscard]]
        constexpr auto decrement(node_base* x) noexcept -> node_base* {
            if (is_header(x)) {
                return x->right;
            }

            // Case 1: `x` has a left subtree.
            // The previous node is the rightmost node in it.
            if (x->left != nullptr) {
                return rightmost(x->left);
            }

            // Case 2: `x` has no left subtree.
            // Climb until `x` is a right child; its parent is previous.
            node_base* parent = x->parent;
            while (!is_header(parent) && x == parent->left) {
                x = parent;
                parent = parent->parent;
            }
            return parent;
        }

        // ── Concepts ────────────────────────────────────────────────────────
        // Whether `Compare` can compare elements with values of other types,
        // which turns on the lookup overloads that take any type.
        template<typename Compare>
        concept transparent = requires { typename Compare::is_transparent; };

        // Whether `Alloc` looks like an allocator. The deduction guides use
        // this to tell a comparator from an allocator.
        template<typename Alloc>
        concept allocator_like = requires(Alloc& alloc, std::size_t n) {
            typename Alloc::value_type;
            alloc.deallocate(alloc.allocate(n), n);
        };

        // ── `struct synth_three_way_fn` ─────────────────────────────────────
        // Orders two values with `<=>` when they have it, and otherwise with
        // `<`, which gives a weak ordering. This is how `std::set` orders its
        // elements when comparing two sets.
        struct synth_three_way_fn {
            template<typename T, typename U>
            [[nodiscard]]
            constexpr auto operator()(
                const T& lhs,
                const U& rhs
            ) const requires requires {
                { lhs < rhs } -> std::convertible_to<bool>;
                { rhs < lhs } -> std::convertible_to<bool>;
            } {
                if constexpr (std::three_way_comparable_with<T, U>) {
                    return lhs <=> rhs;
                } else {
                    if (lhs < rhs) {
                        return std::weak_ordering::less;
                    }

                    if (rhs < lhs) {
                        return std::weak_ordering::greater;
                    }

                    return std::weak_ordering::equivalent;
                }
            }
        };

        template<typename T>
        using synth_three_way_result = decltype(
            synth_three_way_fn()(std::declval<T&>(), std::declval<T&>())
        );
    } // namespace btree_detail

    // ── `class btree_node_handle` ───────────────────────────────────────────
    // A node taken out of a tree with `extract()`, along with the allocator
    // that made it. It can be put back with `insert()`, into the same tree
    // or another one with the same element and allocator types, whatever
    // its comparator.
    template<typename T, typename Allocator>
    class btree_node_handle {
    public:
        // ── Aliases (Public) ────────────────────────────────────────────────
        using value_type = T;

        using allocator_type = Allocator;

        using reference = value_type&;

        using container_node_type = btree_detail::node<value_type>;

        using pointer = container_node_type*;

    private:
        // ── Aliases (Private) ───────────────────────────────────────────────
        using node_allocator_type = std::allocator_traits<
            allocator_type
        >::template rebind_alloc<container_node_type>;

        using node_ator_traits = std::allocator_traits<node_allocator_type>;

        // ── Friends ─────────────────────────────────────────────────────────
        template<typename, typename, typename>
        friend class btree;

        // ── Fields ──────────────────────────────────────────────────────────
        pointer ptr;

        std::optional<node_allocator_type> alloc;

        // ── Constructors (Private) ──────────────────────────────────────────
        // Takes ownership of `ptr`, a node already unlinked from a tree,
        // along with the allocator that made it.
        constexpr btree_node_handle(
            const pointer ptr,
            const node_allocator_type& alloc
        ) noexcept : ptr(ptr), alloc(alloc) {}

        // ── Methods (Private) ───────────────────────────────────────────────
        // Gives up ownership of the node without destroying it, leaving
        // the handle empty. Used when a tree takes the node over.
        [[nodiscard]]
        constexpr auto release() noexcept -> pointer {
            this->alloc.reset();
            return std::exchange(this->ptr, nullptr);
        }

        constexpr void destroy() noexcept {
            if (this->ptr != nullptr) {
                node_ator_traits::destroy(*this->alloc, this->ptr);
                node_ator_traits::deallocate(*this->alloc, this->ptr, 1);
                this->ptr = nullptr;
            }
            this->alloc.reset();
        }

    public:
        // ── Constructors (Public) ───────────────────────────────────────────
        constexpr btree_node_handle() noexcept : ptr(nullptr), alloc() {}

        btree_node_handle(const btree_node_handle&) = delete;

        constexpr btree_node_handle(
            btree_node_handle&& other
        ) noexcept : ptr(std::exchange(other.ptr, nullptr)),
                     alloc(std::move(other.alloc)) {
            other.alloc.reset();
        }

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~btree_node_handle() noexcept { this->destroy(); }

        // ── Overloaded Operators ────────────────────────────────────────────
        auto operator=(
            const btree_node_handle&
        ) -> btree_node_handle& = delete;

        constexpr auto operator=(
            btree_node_handle&& rhs
        ) noexcept -> btree_node_handle& {
            if (this == std::addressof(rhs)) [[unlikely]] {
                return *this;
            }

            // `destroy()` leaves the allocator empty, so the incoming one
            // is always taken, as `std::set`'s node handles do.
            this->destroy();
            this->ptr = std::exchange(rhs.ptr, nullptr);
            this->alloc = std::move(rhs.alloc);
            rhs.alloc.reset();

            return *this;
        }

        [[nodiscard]]
        constexpr auto operator==(
            const btree_node_handle& rhs
        ) const noexcept -> bool { return this->ptr == rhs.ptr; }

        [[nodiscard]]
        constexpr auto operator!=(
            const btree_node_handle& rhs
        ) const noexcept -> bool { return this->ptr != rhs.ptr; }

        // Only a handle holding a node may be dereferenced.
        [[nodiscard]]
        constexpr auto operator*() const noexcept -> reference {
            return this->ptr->value;
        }

        [[nodiscard]]
        explicit constexpr operator bool() const noexcept {
            return this->ptr != nullptr;
        }

        // ── Methods (Public) ────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto empty() const noexcept -> bool {
            return this->ptr == nullptr;
        }

        // Only a handle holding a node has a value.
        [[nodiscard]]
        constexpr auto value() const noexcept -> reference {
            return this->ptr->value;
        }

        // Only a handle holding a node has an allocator.
        [[nodiscard]]
        constexpr auto get_allocator() const noexcept -> allocator_type {
            return allocator_type(*this->alloc);
        }

        constexpr void swap(btree_node_handle& other) noexcept(
            node_ator_traits::propagate_on_container_swap::value ||
            node_ator_traits::is_always_equal::value
        ) {
            using std::swap;
            swap(this->ptr, other.ptr);

            // An allocator that doesn't propagate stays put, unless one of
            // the handles has none to keep.
            if (
                !this->alloc.has_value() ||
                !other.alloc.has_value() ||
                node_ator_traits::propagate_on_container_swap::value
            ) {
                swap(this->alloc, other.alloc);
            }
        }

        // ── Friend Functions ────────────────────────────────────────────────
        friend constexpr void swap(
            btree_node_handle& lhs,
            btree_node_handle& rhs
        ) noexcept(noexcept(lhs.swap(rhs))) {
            lhs.swap(rhs);
        }
    };

    // ── `struct btree_insert_return` ────────────────────────────────────────
    // What inserting a node handle gives back: where the element is,
    // whether the node went in, and the node itself if it didn't.
    template<typename Iterator, typename NodeType>
    struct btree_insert_return {
        // ── Fields ──────────────────────────────────────────────────────────
        Iterator position;

        bool inserted;

        NodeType node;
    };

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
        // ── Forward Declarations (Public) ───────────────────────────────────
        class iterator;

        class const_iterator;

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

        using reverse_iterator = std::reverse_iterator<iterator>;

        using const_reverse_iterator = std::reverse_iterator<const_iterator>;

        using node_type = btree_node_handle<value_type, allocator_type>;

        using insert_return_type = btree_insert_return<iterator, node_type>;

    private:
        // ── Aliases (Private) ───────────────────────────────────────────────
        using node_base = btree_detail::node_base;

        using node = btree_detail::node<value_type>;

        using node_allocator_type = ator_traits::template rebind_alloc<node>;

        using node_ator_traits = std::allocator_traits<node_allocator_type>;

        // ── Fields ──────────────────────────────────────────────────────────
        node_base* root;

        // Sits one past the largest element. See `node_base`.
        node_base header;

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

        // The header, which `end()` points at. Iterators hold non-`const`
        // links even into a `const` tree; they only ever read through them.
        [[nodiscard]]
        constexpr auto end_node() const noexcept -> node_base* {
            return const_cast<node_base*>(std::addressof(this->header));
        }

        // Points the header at itself, as it is in an empty tree.
        constexpr void reset_header() noexcept {
            this->header.parent = nullptr;
            this->header.left = this->end_node();
            this->header.right = this->end_node();
        }

        // Makes `new_root` the root of this tree, which must hold no nodes,
        // with `min` and `max` as its smallest and largest elements.
        constexpr void install(
            node_base* const new_root,
            node_base* const min,
            node_base* const max
        ) noexcept {
            this->root = new_root;
            if (new_root == nullptr) {
                this->reset_header();
                return;
            }

            new_root->parent = this->end_node();
            this->header.left = min;
            this->header.right = max;
        }

        // Takes every node from `other`, which must use an equal allocator,
        // and leaves it empty. This tree must hold no nodes.
        constexpr void take_nodes(btree& other) noexcept {
            this->install(
                other.root,
                other.header.left,
                other.header.right
            );
            this->sz = std::exchange(other.sz, 0);
            other.root = nullptr;
            other.reset_header();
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
                    btree_detail::leftmost(copy),
                    btree_detail::rightmost(copy)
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
                    btree_detail::leftmost(copy),
                    btree_detail::rightmost(copy)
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

            node_base* parent = this->end_node();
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
                this->header.left = target;
            }
            if (is_new_max) {
                this->header.right = target;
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

            if (parent == nullptr) {
                this->root = target;
                target->parent = this->end_node();
                this->header.left = this->header.right = target;
            } else {
                target->parent = parent;
                if (as_left) {
                    parent->left = target;
                    if (parent == this->header.left) {
                        this->header.left = target;
                    }
                } else {
                    parent->right = target;
                    if (parent == this->header.right) {
                        this->header.right = target;
                    }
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

            if (btree_detail::is_header(hint)) {
                // The hint is `end()`, so `target` belongs there if it comes
                // after the current maximum.
                if (
                    this->root != nullptr &&
                    this->cmp(btree::value_of(this->header.right), value)
                ) {
                    this->attach_node(target, this->header.right, false);
                    return target;
                }
            } else if (this->cmp(value, btree::value_of(hint))) {
                // `target` comes before `hint`. If it also comes after the
                // element before `hint`, it belongs between the two.
                node_base* const before = hint == this->header.left
                    ? nullptr
                    : btree_detail::decrement(hint);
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
                node_base* const after = hint == this->header.right
                    ? nullptr
                    : btree_detail::increment(hint);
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
            // Stepping off either end lands on the header, which is what an
            // empty tree's min and max are.
            if (target == this->header.left) {
                this->header.left = btree_detail::increment(target);
            }
            if (target == this->header.right) {
                this->header.right = btree_detail::decrement(target);
            }

            if (target->left == nullptr) {
                this->transplant_node(target, target->right);
            } else if (target->right == nullptr) {
                this->transplant_node(target, target->left);
            } else {
                node_base* const successor =
                    btree_detail::leftmost(target->right);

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
            node_base* const next = btree_detail::increment(target);
            this->destroy_node(this->extract_node(target));
            return next;
        }

        // Returns the node equivalent to `key`, or the header if there
        // isn't one.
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

            return this->end_node();
        }

        // Returns the first node whose value is not less than `key`, or the
        // header if there isn't one. Walks down from the root once: each
        // node that qualifies is remembered before looking left for an
        // earlier one, and each node that doesn't sends the search right.
        template<typename K>
        [[nodiscard]]
        constexpr auto lower_bound_node(const K& key) const -> node_base* {
            node_base* current = this->root;
            node_base* result = this->end_node();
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

        // Returns the first node whose value is greater than `key`, or the
        // header if there isn't one. Walks down the same way as
        // `lower_bound_node()`, but a node equivalent to `key` doesn't
        // qualify.
        template<typename K>
        [[nodiscard]]
        constexpr auto upper_bound_node(const K& key) const -> node_base* {
            node_base* current = this->root;
            node_base* result = this->end_node();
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
                first != this->end_node() &&
                !this->cmp(key, btree::value_of(first))
            ) {
                return {first, btree_detail::increment(first)};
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
                first == this->end_node() ||
                this->cmp(key, btree::value_of(first))
            ) {
                return this->end_node();
            }
            return first;
        }

    public:
        // ── iterator ────────────────────────────────────────────────────────
        class iterator {
        public:
            // ── Aliases ─────────────────────────────────────────────────────
            using iterator_category = std::bidirectional_iterator_tag;

            using iterator_concept = std::bidirectional_iterator_tag;

            using value_type = btree::value_type;

            using size_type = btree::size_type;

            using difference_type = btree::difference_type;

            using reference = const value_type&;

            using const_reference = const value_type&;

            using pointer = std::allocator_traits<
                btree::allocator_type
            >::const_pointer;

            using const_pointer = std::allocator_traits<
                btree::allocator_type
            >::const_pointer;

        private:
            // ── Friends ─────────────────────────────────────────────────────
            friend class btree;

            friend class const_iterator;

            // ── Fields ──────────────────────────────────────────────────────
            // An element's node, the tree's header for `end()`, or null for
            // a default-constructed iterator.
            btree_detail::node_base* current;

            // ── Constructors (Private) ──────────────────────────────────────
            explicit constexpr iterator(
                btree_detail::node_base* const current
            ) noexcept : current(current) {}

        public:
            // ── Constructors (Public) ───────────────────────────────────────
            constexpr iterator() noexcept : current(nullptr) {}

            explicit constexpr iterator(
                btree& tree
            ) noexcept : current(tree.header.left) {}

            constexpr iterator(const iterator&) noexcept = default;

            constexpr iterator(iterator&&) noexcept = default;

            // ── Destructor ──────────────────────────────────────────────────
            constexpr ~iterator() noexcept = default;

            // ── Overloaded Operators ────────────────────────────────────────
            constexpr auto operator=(
                const iterator&
            ) noexcept -> iterator& = default;

            constexpr auto operator=(
                iterator&&
            ) noexcept -> iterator& = default;

            [[nodiscard]]
            constexpr auto operator==(
                const iterator& other
            ) const noexcept -> bool {
                return this->current == other.current;
            }

            [[nodiscard]]
            constexpr auto operator*() const noexcept -> reference {
                return btree::value_of(this->current);
            }

            [[nodiscard]]
            constexpr auto operator->() const noexcept -> pointer {
                return std::addressof(btree::value_of(this->current));
            }

            constexpr auto operator++() noexcept -> iterator& {
                this->current = btree_detail::increment(this->current);
                return *this;
            }

            constexpr auto operator++(int) noexcept -> iterator {
                iterator tmp = *this;
                ++*this;
                return tmp;
            }

            // Decrementing `end()` yields the maximum element.
            constexpr auto operator--() noexcept -> iterator& {
                this->current = btree_detail::decrement(this->current);
                return *this;
            }

            constexpr auto operator--(int) noexcept -> iterator {
                iterator tmp = *this;
                --*this;
                return tmp;
            }

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            constexpr auto value() const noexcept -> std::optional<
                std::reference_wrapper<const value_type>
            > {
                if (!this->has_value()) {
                    return std::nullopt;
                }
                return std::cref(btree::value_of(this->current));
            }

            [[nodiscard]]
            constexpr auto has_value() const noexcept -> bool {
                return this->current != nullptr &&
                    !btree_detail::is_header(this->current);
            }
        };

        // ── const_iterator ──────────────────────────────────────────────────
        class const_iterator {
        public:
            // ── Aliases ─────────────────────────────────────────────────────
            using iterator_category = std::bidirectional_iterator_tag;

            using iterator_concept = std::bidirectional_iterator_tag;

            using value_type = btree::value_type;

            using size_type = btree::size_type;

            using difference_type = btree::difference_type;

            using reference = const value_type&;

            using const_reference = const value_type&;

            using pointer = std::allocator_traits<
                btree::allocator_type
            >::const_pointer;

            using const_pointer = std::allocator_traits<
                btree::allocator_type
            >::const_pointer;

        private:
            // ── Friends ─────────────────────────────────────────────────────
            friend class btree;

            // ── Fields ──────────────────────────────────────────────────────
            // An element's node, the tree's header for `end()`, or null for
            // a default-constructed iterator.
            btree_detail::node_base* current;

            // ── Constructors (Private) ──────────────────────────────────────
            explicit constexpr const_iterator(
                btree_detail::node_base* const current
            ) noexcept : current(current) {}

        public:
            // ── Constructors ────────────────────────────────────────────────
            constexpr const_iterator() noexcept : current(nullptr) {}

            explicit constexpr const_iterator(
                const btree& tree
            ) noexcept : current(tree.header.left) {}

            constexpr const_iterator(
                const iterator& it
            ) noexcept : current(it.current) {}

            constexpr const_iterator(const const_iterator&) noexcept = default;

            constexpr const_iterator(const_iterator&&) noexcept = default;

            // ── Destructor ──────────────────────────────────────────────────
            constexpr ~const_iterator() noexcept = default;

            // ── Overloaded Operators ────────────────────────────────────────
            constexpr auto operator=(
                const const_iterator&
            ) noexcept -> const_iterator& = default;

            constexpr auto operator=(
                const_iterator&&
            ) noexcept -> const_iterator& = default;

            [[nodiscard]]
            constexpr auto operator==(
                const const_iterator& other
            ) const noexcept -> bool {
                return this->current == other.current;
            }

            [[nodiscard]]
            constexpr auto operator*() const noexcept -> reference {
                return btree::value_of(this->current);
            }

            [[nodiscard]]
            constexpr auto operator->() const noexcept -> pointer {
                return std::addressof(btree::value_of(this->current));
            }

            constexpr auto operator++() noexcept -> const_iterator& {
                this->current = btree_detail::increment(this->current);
                return *this;
            }

            constexpr auto operator++(int) noexcept -> const_iterator {
                const_iterator tmp = *this;
                ++*this;
                return tmp;
            }

            // Decrementing `end()` yields the maximum element.
            constexpr auto operator--() noexcept -> const_iterator& {
                this->current = btree_detail::decrement(this->current);
                return *this;
            }

            constexpr auto operator--(int) noexcept -> const_iterator {
                const_iterator tmp = *this;
                --*this;
                return tmp;
            }

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            constexpr auto value() const noexcept -> std::optional<
                std::reference_wrapper<const value_type>
            > {
                if (!this->has_value()) {
                    return std::nullopt;
                }
                return std::cref(btree::value_of(this->current));
            }

            [[nodiscard]]
            constexpr auto has_value() const noexcept -> bool {
                return this->current != nullptr &&
                    !btree_detail::is_header(this->current);
            }
        };

        // ── Constructors ────────────────────────────────────────────────────
        constexpr btree() : btree(compare_type()) {}

        explicit constexpr btree(
            const compare_type& comp,
            const allocator_type& alloc = allocator_type()
        ) : root(nullptr),
            header(),
            sz(0),
            alloc(alloc),
            cmp(comp) {
            this->reset_header();
        }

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
            header(),
            sz(0),
            alloc(std::move(other.alloc)),
            cmp(other.cmp) {
            this->reset_header();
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

            return {iterator(result.first), result.second};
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

            return iterator(position);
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
                    .position = iterator(position),
                    .inserted = true,
                    .node = node_type()
                };
            }

            // An equivalent element is already in the tree, so the node is
            // handed back.
            return {
                .position = iterator(position),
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

            return iterator(position);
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
            return iterator(this->erase_node(pos.current));
        }

        constexpr auto erase(
            const_iterator first,
            const_iterator last
        ) -> iterator {
            if (first == this->cbegin() && last == this->cend()) {
                this->clear();
                return this->end();
            }

            btree_detail::node_base* current = first.current;
            while (current != last.current) {
                current = this->erase_node(current);
            }
            return iterator(current);
        }

        // Erases the element equivalent to `key`, if there is one, and
        // returns how many were erased (0 or 1).
        constexpr auto erase(const key_type& key) -> size_type {
            btree_detail::node_base* const found = this->find_node(key);
            if (found == this->end_node()) {
                return 0;
            }

            this->erase_node(found);
            return 1;
        }

        // Erases every element equivalent to `key`, which can be any type
        // the comparator accepts, and returns how many were erased.
        template<typename K> requires(
            btree_detail::transparent<compare_type> &&
            !std::is_convertible_v<K&&, iterator> &&
            !std::is_convertible_v<K&&, const_iterator>
        )
        constexpr auto erase(K&& key) -> size_type {
            const auto [first, last] = this->equal_range_node(key);
            size_type count = 0;
            for (
                btree_detail::node_base* current = first;
                current != last;
                current = this->erase_node(current)
            ) {
                ++count;
            }
            return count;
        }

        constexpr auto begin() noexcept -> iterator {
            return iterator(this->header.left);
        }

        [[nodiscard]]
        constexpr auto begin() const noexcept -> const_iterator {
            return const_iterator(this->header.left);
        }

        [[nodiscard]]
        constexpr auto cbegin() const noexcept -> const_iterator {
            return const_iterator(this->header.left);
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
            return iterator(this->end_node());
        }

        [[nodiscard]]
        constexpr auto end() const noexcept -> const_iterator {
            return const_iterator(this->end_node());
        }

        [[nodiscard]]
        constexpr auto cend() const noexcept -> const_iterator {
            return const_iterator(this->end_node());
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
            this->root = nullptr;
            this->reset_header();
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

            // Each root has to be pointed at its new header, so the nodes
            // are handed across rather than swapped field by field.
            btree_detail::node_base* const this_root = this->root;
            btree_detail::node_base* const this_min = this->header.left;
            btree_detail::node_base* const this_max = this->header.right;
            this->install(other.root, other.header.left, other.header.right);
            other.install(this_root, this_min, this_max);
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
            btree_detail::node_base* const found = this->find_node(key);
            if (found == this->end_node()) {
                return node_type();
            }
            return this->extract(const_iterator(found));
        }

        // Takes out the first element equivalent to `key`, which can be any
        // type the comparator accepts.
        template<typename K> requires(
            btree_detail::transparent<compare_type> &&
            !std::is_convertible_v<K&&, iterator> &&
            !std::is_convertible_v<K&&, const_iterator>
        )
        constexpr auto extract(K&& key) -> node_type {
            btree_detail::node_base* const found = this->find_first_node(key);
            if (found == this->end_node()) {
                return node_type();
            }
            return this->extract(const_iterator(found));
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

            btree_detail::node_base* current = source.header.left;
            btree_detail::node_base* const source_end = source.end_node();
            while (current != source_end) {
                // Find the next node first: `extract_node()` relinks
                // `source`, but never moves or frees any other node.
                btree_detail::node_base* const next =
                    btree_detail::increment(current);

                // Find where `current` belongs here before unlinking it, so
                // an element with an equivalent value stays in `source`.
                const value_type& value = btree::value_of(current);
                btree_detail::node_base* parent = nullptr;
                bool as_left = false;
                bool duplicate = false;
                for (
                    btree_detail::node_base* visited = this->root;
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
            return iterator(this->find_node(key));
        }

        [[nodiscard]]
        constexpr auto find(const key_type& key) const -> const_iterator {
            return const_iterator(this->find_node(key));
        }

        template<typename K> requires btree_detail::transparent<compare_type>
        [[nodiscard]]
        constexpr auto find(const K& key) -> iterator {
            return iterator(this->find_first_node(key));
        }

        template<typename K> requires btree_detail::transparent<compare_type>
        [[nodiscard]]
        constexpr auto find(const K& key) const -> const_iterator {
            return const_iterator(this->find_first_node(key));
        }

        [[nodiscard]]
        constexpr auto count(const key_type& key) const -> size_type {
            return this->contains(key) ? 1 : 0;
        }

        template<typename K> requires btree_detail::transparent<compare_type>
        [[nodiscard]]
        constexpr auto count(const K& key) const -> size_type {
            const auto [first, last] = this->equal_range_node(key);
            return static_cast<size_type>(
                std::distance(const_iterator(first), const_iterator(last))
            );
        }

        [[nodiscard]]
        constexpr auto contains(const key_type& key) const -> bool {
            // Follow the one path down from the root that `key` would take
            // if it were inserted.
            return this->find_node(key) != this->end_node();
        }

        template<typename K> requires btree_detail::transparent<compare_type>
        [[nodiscard]]
        constexpr auto contains(const K& key) const -> bool {
            return this->find_first_node(key) != this->end_node();
        }

        [[nodiscard]]
        constexpr auto lower_bound(const key_type& key) -> iterator {
            return iterator(this->lower_bound_node(key));
        }

        [[nodiscard]]
        constexpr auto lower_bound(
            const key_type& key
        ) const -> const_iterator {
            return const_iterator(this->lower_bound_node(key));
        }

        template<typename K> requires btree_detail::transparent<compare_type>
        [[nodiscard]]
        constexpr auto lower_bound(const K& key) -> iterator {
            return iterator(this->lower_bound_node(key));
        }

        template<typename K> requires btree_detail::transparent<compare_type>
        [[nodiscard]]
        constexpr auto lower_bound(const K& key) const -> const_iterator {
            return const_iterator(this->lower_bound_node(key));
        }

        [[nodiscard]]
        constexpr auto upper_bound(const key_type& key) -> iterator {
            return iterator(this->upper_bound_node(key));
        }

        [[nodiscard]]
        constexpr auto upper_bound(
            const key_type& key
        ) const -> const_iterator {
            return const_iterator(this->upper_bound_node(key));
        }

        template<typename K> requires btree_detail::transparent<compare_type>
        [[nodiscard]]
        constexpr auto upper_bound(const K& key) -> iterator {
            return iterator(this->upper_bound_node(key));
        }

        template<typename K> requires btree_detail::transparent<compare_type>
        [[nodiscard]]
        constexpr auto upper_bound(const K& key) const -> const_iterator {
            return const_iterator(this->upper_bound_node(key));
        }

        [[nodiscard]]
        constexpr auto equal_range(
            const key_type& key
        ) -> std::pair<iterator, iterator> {
            const auto [first, last] = this->equal_range_node(key);
            return {iterator(first), iterator(last)};
        }

        [[nodiscard]]
        constexpr auto equal_range(
            const key_type& key
        ) const -> std::pair<const_iterator, const_iterator> {
            const auto [first, last] = this->equal_range_node(key);
            return {const_iterator(first), const_iterator(last)};
        }

        template<typename K> requires btree_detail::transparent<compare_type>
        [[nodiscard]]
        constexpr auto equal_range(
            const K& key
        ) -> std::pair<iterator, iterator> {
            const auto [first, last] = this->equal_range_node(key);
            return {iterator(first), iterator(last)};
        }

        template<typename K> requires btree_detail::transparent<compare_type>
        [[nodiscard]]
        constexpr auto equal_range(
            const K& key
        ) const -> std::pair<const_iterator, const_iterator> {
            const auto [first, last] = this->equal_range_node(key);
            return {const_iterator(first), const_iterator(last)};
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
            return std::cref(btree::value_of(this->header.left));
        }

        [[nodiscard]]
        constexpr auto maximum() const noexcept -> std::optional<
            std::reference_wrapper<const value_type>
        > {
            if (this->root == nullptr) {
                return std::nullopt;
            }
            return std::cref(btree::value_of(this->header.right));
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    template<
        std::input_iterator InputIt,
        typename Comp = std::less<std::iter_value_t<InputIt>>,
        typename Alloc = std::allocator<std::iter_value_t<InputIt>>
    > requires(
        !btree_detail::allocator_like<Comp> &&
        btree_detail::allocator_like<Alloc>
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
        !btree_detail::allocator_like<Comp> &&
        btree_detail::allocator_like<Alloc>
    )
    btree(
        std::initializer_list<T>,
        Comp = Comp(),
        Alloc = Alloc()
    ) -> btree<T, Comp, Alloc>;

    template<
        std::input_iterator InputIt,
        typename Alloc
    > requires btree_detail::allocator_like<Alloc>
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
        requires btree_detail::allocator_like<Alloc>
    btree(std::initializer_list<T>, Alloc) -> btree<T, std::less<T>, Alloc>;

    template<
        std::ranges::input_range R,
        typename Comp = std::less<std::ranges::range_value_t<R>>,
        typename Alloc = std::allocator<std::ranges::range_value_t<R>>
    > requires(
        !btree_detail::allocator_like<Comp> &&
        btree_detail::allocator_like<Alloc>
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
    > requires btree_detail::allocator_like<Alloc>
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
    ) -> btree_detail::synth_three_way_result<T> {
        return std::lexicographical_compare_three_way(
            lhs.begin(),
            lhs.end(),
            rhs.begin(),
            rhs.end(),
            btree_detail::synth_three_way_fn()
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
