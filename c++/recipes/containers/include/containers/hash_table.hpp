#ifndef CONTAINERS_HASH_TABLE_HPP
#define CONTAINERS_HASH_TABLE_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <bit>
#include <concepts>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <memory_resource>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <utility>

// Local Includes
#include "containers/detail/hash_table/bucket_index.hpp"
#include "containers/detail/hash_table/concepts.hpp"
#include "containers/detail/hash_table/const_iterator.hpp"
#include "containers/detail/hash_table/const_local_iterator.hpp"
#include "containers/detail/hash_table/insert_return.hpp"
#include "containers/detail/hash_table/node.hpp"
#include "containers/detail/hash_table/node_base.hpp"
#include "containers/detail/hash_table/node_handle.hpp"

namespace containers {
    // ── `class hash_table` Definition ───────────────────────────────────────
    // An unordered container of unique keys, with the same interface as
    // `std::unordered_set<Key, Hash, Pred, Allocator>`.
    //
    // Every element is in its own node, and all the nodes are in one linked
    // list, with the nodes of each bucket next to each other. The table grows
    // to keep the average number of elements in a bucket at or below
    // `max_load_factor()`, so finding, inserting and erasing by key all take
    // constant time on average. Visiting every element takes time linear in
    // the number of elements, however many buckets there are.
    //
    // The number of buckets is always zero or a power of two. A table that
    // has never held anything has no buckets, and allocates nothing.
    //
    // Iterators stay valid for as long as their element is in a table, even
    // when it rehashes, but rehashing changes the order they visit elements
    // in.
    template<
        typename Key,
        typename Hash = std::hash<Key>,
        typename Pred = std::equal_to<Key>,
        typename Allocator = std::allocator<Key>
    >
    class hash_table {
        static_assert(
            std::is_same_v<typename Allocator::value_type, Key>,
            "containers::hash_table: Allocator::value_type must be Key"
        );

    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using key_type = Key;

        using value_type = Key;

        using hasher = Hash;

        using key_equal = Pred;

        using allocator_type = Allocator;

        using size_type = std::size_t;

        using difference_type = std::ptrdiff_t;

        using reference = value_type&;

        using const_reference = const value_type&;

        using pointer = std::allocator_traits<allocator_type>::pointer;

        using const_pointer =
            std::allocator_traits<allocator_type>::const_pointer;

        using const_iterator =
            detail::hash_table::const_iterator<Key, Allocator>;

        // Elements can't be changed in place, so both are the same type.
        using iterator = const_iterator;

        using const_local_iterator =
            detail::hash_table::const_local_iterator<Key, Allocator>;

        using local_iterator = const_local_iterator;

        using node_type =
            detail::hash_table::node_handle<Key, Allocator>;

        using insert_return_type =
            detail::hash_table::insert_return<iterator, node_type>;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using alloc_traits = std::allocator_traits<allocator_type>;

        using node_base = detail::hash_table::node_base;

        using table_node = detail::hash_table::node<value_type>;

        using node_allocator_type =
            alloc_traits::template rebind_alloc<table_node>;

        using node_alloc_traits = std::allocator_traits<node_allocator_type>;

        using node_pointer = node_alloc_traits::pointer;

        // A bucket is the node before its first one, or null if it is empty.
        // Nodes only link forwards, and taking one out changes the link of
        // the node before it.
        using bucket_type = node_base*;

        using bucket_allocator_type =
            alloc_traits::template rebind_alloc<bucket_type>;

        using bucket_alloc_traits =
            std::allocator_traits<bucket_allocator_type>;

        using bucket_pointer = bucket_alloc_traits::pointer;

        // ── Constants (Private) ─────────────────────────────────────────────
        // How many buckets a table with none gets for its first element.
        static constexpr size_type first_bucket_count = 8;

        // ── Friends ─────────────────────────────────────────────────────────
        // `merge` takes nodes from tables with other hash functions.
        template<typename, typename, typename, typename>
        friend class hash_table;

        // ── Fields ──────────────────────────────────────────────────────────
        [[no_unique_address]]
        hasher hash;

        [[no_unique_address]]
        key_equal equal;

        [[no_unique_address]]
        allocator_type alloc;

        // Comes before the first element's node, and holds no value.
        node_base head;

        // Null if there are no buckets.
        bucket_type* buckets;

        size_type bucket_count_;

        size_type count_;

        float max_load;

        // ── Static Methods (Private) ────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto value_of(
            node_base* const node
        ) noexcept -> reference {
            return static_cast<table_node*>(node)->value;
        }

        // ── Methods (Private) ───────────────────────────────────────────────
        template<typename K>
        [[nodiscard]]
        constexpr auto hash_of(const K& key) const -> size_type {
            return static_cast<size_type>(this->hash(key));
        }

        // The bucket for `hash`. There must be some buckets.
        [[nodiscard]]
        constexpr auto index_of(
            const size_type hash
        ) const noexcept -> size_type {
            return detail::hash_table::bucket_index(
                hash,
                this->bucket_count_
            );
        }

        // The node before the one with a key equal to `key`, whose hash is
        // `hash`, or null if there is no such key.
        template<typename K>
        [[nodiscard]]
        constexpr auto find_before(
            const K& key,
            const size_type hash
        ) const -> node_base* {
            if (this->empty()) {
                return nullptr;
            }

            const size_type index = this->index_of(hash);
            node_base* previous = this->buckets[index];
            if (previous == nullptr) {
                return nullptr;
            }

            while (true) {
                node_base* const node = previous->next;
                if (
                    node->hash == hash &&
                    static_cast<bool>(this->equal(key, value_of(node)))
                ) {
                    return previous;
                }
                if (
                    !node->has_next() ||
                    this->index_of(node->next->hash) != index
                ) {
                    return nullptr;
                }
                previous = node;
            }
        }

        // The node with a key equal to `key`, or null if there is none.
        template<typename K>
        [[nodiscard]]
        constexpr auto find_node(
            const K& key,
            const size_type hash
        ) const -> node_base* {
            node_base* const previous = this->find_before(key, hash);
            return previous == nullptr ? nullptr : previous->next;
        }

        template<typename K>
        [[nodiscard]]
        constexpr auto find_node(const K& key) const -> node_base* {
            return this->find_node(key, this->hash_of(key));
        }

        // The node before `node`, which must be in this table.
        [[nodiscard]]
        constexpr auto node_before(
            const node_base* const node
        ) const noexcept -> node_base* {
            node_base* previous = this->buckets[this->index_of(node->hash)];
            while (previous->next != node) {
                previous = previous->next;
            }
            return previous;
        }

        // Puts `node`, whose hash is already set, first in its bucket. There
        // must be some buckets.
        constexpr void link(node_base* const node) noexcept {
            bucket_type& bucket = this->buckets[this->index_of(node->hash)];
            if (bucket != nullptr) {
                node->next = bucket->next;
                bucket->next = node;
                return;
            }

            // An empty bucket goes at the front of the list. The bucket that
            // was there now comes after `node`.
            node->next = this->head.next;
            this->head.next = node;
            bucket = &this->head;
            if (node->has_next()) {
                this->buckets[this->index_of(node->next->hash)] = node;
            }
        }

        // Takes the node after `previous` out of the table, and returns it.
        // Every other element stays in its own node, so iterators to them
        // stay valid.
        constexpr auto detach_after(
            node_base* const previous
        ) noexcept -> node_base* {
            node_base* const node = previous->next;
            node_base* const following = node->next;
            const size_type index = this->index_of(node->hash);

            bool ends_bucket = true;
            if (following != nullptr) {
                const size_type next_index = this->index_of(following->hash);
                if (next_index == index) {
                    ends_bucket = false;
                } else {
                    this->buckets[next_index] = previous;
                }
            }
            if (ends_bucket && this->buckets[index] == previous) {
                this->buckets[index] = nullptr;
            }

            previous->next = following;
            node->next = nullptr;
            --this->count_;
            return node;
        }

        // The fewest buckets that keep `count` elements within the maximum
        // load factor.
        [[nodiscard]]
        constexpr auto least_buckets(
            const size_type count
        ) const noexcept -> size_type {
            const double least = static_cast<double>(count) /
                static_cast<double>(this->max_load);
            if (least >= static_cast<double>(this->max_bucket_count())) {
                // Converting something too large would be undefined.
                return std::numeric_limits<size_type>::max();
            }

            const auto rounded = static_cast<size_type>(least);
            return static_cast<double>(rounded) < least
                ? rounded + 1
                : rounded;
        }

        // Replaces the buckets with at least `least` new ones, or none if
        // `least` is 0, which is only allowed if there are no elements. If
        // allocating them throws, the table is unchanged.
        constexpr void set_bucket_count(const size_type least) {
            if (least > this->max_bucket_count()) {
                throw std::length_error("containers::hash_table");
            }

            const size_type new_count = least == 0
                ? 0
                : std::max(
                    std::bit_ceil(least),
                    detail::hash_table::min_bucket_count
                );
            if (new_count == this->bucket_count_) {
                return;
            }

            bucket_type* const made = this->make_buckets(new_count);
            this->free_buckets();
            this->buckets = made;
            this->bucket_count_ = new_count;

            node_base* node = std::exchange(this->head.next, nullptr);
            while (node != nullptr) {
                this->link(std::exchange(node, node->next));
            }
        }

        // Makes sure that there are enough buckets for `count` elements.
        constexpr void grow_for(const size_type count) {
            if (
                this->bucket_count_ != 0 &&
                static_cast<double>(count) <=
                    static_cast<double>(this->max_load) *
                    static_cast<double>(this->bucket_count_)
            ) {
                return;
            }

            // At least doubling keeps inserting constant time on average.
            this->set_bucket_count(
                std::max({
                    this->least_buckets(count),
                    this->bucket_count_ * 2,
                    first_bucket_count
                })
            );
        }

        [[nodiscard]]
        constexpr auto make_buckets(const size_type count) -> bucket_type* {
            if (count == 0) {
                return nullptr;
            }

            bucket_allocator_type bucket_alloc(this->alloc);
            bucket_type* const made = std::to_address(
                bucket_alloc_traits::allocate(bucket_alloc, count)
            );
            for (size_type i = 0; i < count; ++i) {
                std::construct_at(made + i, nullptr);
            }
            return made;
        }

        constexpr void free_buckets() noexcept {
            if (this->buckets != nullptr) {
                bucket_allocator_type bucket_alloc(this->alloc);
                bucket_alloc_traits::deallocate(
                    bucket_alloc,
                    std::pointer_traits<bucket_pointer>::pointer_to(
                        *this->buckets
                    ),
                    this->bucket_count_
                );
            }
            this->buckets = nullptr;
            this->bucket_count_ = 0;
        }

        // Frees all nodes and buckets.
        constexpr void reset() noexcept {
            this->clear();
            this->free_buckets();
        }

        // Exchanges all nodes and buckets with `other`, and the maximum load
        // factors, but not the function objects or allocators.
        constexpr void swap_nodes(hash_table& other) noexcept {
            using std::swap;
            swap(this->head, other.head);
            swap(this->buckets, other.buckets);
            swap(this->bucket_count_, other.bucket_count_);
            swap(this->count_, other.count_);
            swap(this->max_load, other.max_load);
            this->adopt_first();
            other.adopt_first();
        }

        // Points the first element's bucket, if there is one, back to this
        // table's own `head`.
        constexpr void adopt_first() noexcept {
            if (this->head.has_next()) {
                this->buckets[this->index_of(this->head.next->hash)] =
                    &this->head;
            }
        }

        // The value is constructed on its own because the allocator must
        // construct elements, but not the nodes that hold them.
        template<typename... Args>
        [[nodiscard]]
        constexpr auto make_node(Args&&... args) -> table_node* {
            node_allocator_type node_alloc(this->alloc);
            const node_pointer p = node_alloc_traits::allocate(node_alloc, 1);
            table_node* const made = std::construct_at(
                std::to_address(p),
                detail::hash_table::deferred_value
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
            node_type::free_node(this->alloc, static_cast<table_node*>(node));
        }

        // Moves the node out of `handle` and into the table. Its key, whose
        // hash is `hash`, must not be here yet. If growing the table throws,
        // the node stays in `handle`.
        constexpr auto insert_new(
            node_type& handle,
            const size_type hash
        ) -> iterator {
            this->grow_for(this->count_ + 1);

            node_base* const node = handle.release();
            node->hash = hash;
            this->link(node);
            ++this->count_;
            return iterator(node);
        }

        // Makes an element from `key`, unless an equal one is already here.
        template<typename K>
        constexpr auto insert_key(K&& key) -> std::pair<iterator, bool> {
            const size_type hash = this->hash_of(key);
            node_base* const found = this->find_node(key, hash);
            if (found != nullptr) {
                return {iterator(found), false};
            }

            node_type made(
                this->make_node(std::forward<K>(key)),
                this->alloc
            );
            return {this->insert_new(made, hash), true};
        }

        // Moves the node out of `handle`, which must have one, and into the
        // table, unless its key is already here.
        constexpr auto insert_node(
            node_type& handle
        ) -> std::pair<iterator, bool> {
            const size_type hash = this->hash_of(handle.value());
            node_base* const found = this->find_node(handle.value(), hash);
            if (found != nullptr) {
                return {iterator(found), false};
            }
            return {this->insert_new(handle, hash), true};
        }

        // Inserts the elements of `[first, last)`.
        template<typename It, typename Sent>
        constexpr void insert_from(It first, const Sent last) {
            if constexpr (
                std::forward_iterator<It> || std::sized_sentinel_for<Sent, It>
            ) {
                // Don't do this if there are elements already, because they
                // may be the same ones, which need no more room.
                if (this->empty() && first != last) {
                    this->grow_for(
                        static_cast<size_type>(
                            std::ranges::distance(first, last)
                        )
                    );
                }
            }

            for (; first != last; ++first) {
                if constexpr (
                    std::is_same_v<
                        std::remove_cvref_t<std::iter_reference_t<It>>,
                        value_type
                    >
                ) {
                    // No node is needed if the key is already here.
                    this->insert_key(*first);
                } else {
                    this->emplace(*first);
                }
            }
        }

        // Fills this table, which must have no elements or buckets, with
        // copies of `other`'s elements, or with the elements themselves if
        // `other` is an rvalue. The copy has the same buckets in the same
        // order, so it needs no hashing.
        template<typename Other>
        constexpr void clone_nodes(Other&& other) {
            this->max_load = other.max_load;
            if (other.empty()) {
                return;
            }
            this->set_bucket_count(other.bucket_count_);

            node_base* last = &this->head;
            for (
                node_base* node = other.head.next;
                node != nullptr;
                node = node->next
            ) {
                node_base* made;
                if constexpr (std::is_lvalue_reference_v<Other>) {
                    made = this->make_node(std::as_const(value_of(node)));
                } else {
                    made = this->make_node(std::move(value_of(node)));
                }
                made->hash = node->hash;

                bucket_type& bucket =
                    this->buckets[this->index_of(made->hash)];
                if (bucket == nullptr) {
                    bucket = last;
                }
                last->next = made;
                last = made;
                ++this->count_;
            }
        }

        // Removes the element equal to `key`, and returns how many were
        // removed.
        template<typename K>
        constexpr auto erase_key(const K& key) -> size_type {
            node_base* const previous =
                this->find_before(key, this->hash_of(key));
            if (previous == nullptr) {
                return 0;
            }

            this->free_node(this->detach_after(previous));
            return 1;
        }

        template<typename K>
        [[nodiscard]]
        constexpr auto extract_key(const K& key) -> node_type {
            node_base* const previous =
                this->find_before(key, this->hash_of(key));
            if (previous == nullptr) {
                return node_type();
            }
            return this->extract_after(previous);
        }

        [[nodiscard]]
        constexpr auto extract_after(node_base* const previous) -> node_type {
            return node_type(
                static_cast<table_node*>(this->detach_after(previous)),
                this->alloc
            );
        }

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr hash_table() noexcept(
            std::is_nothrow_default_constructible_v<hasher> &&
            std::is_nothrow_copy_constructible_v<hasher> &&
            std::is_nothrow_default_constructible_v<key_equal> &&
            std::is_nothrow_copy_constructible_v<key_equal> &&
            std::is_nothrow_default_constructible_v<allocator_type>
        ) : hash_table(0) {}

        // In every constructor, `n` is the fewest buckets to start with.
        constexpr explicit hash_table(
            const size_type n,
            const hasher& hash = hasher(),
            const key_equal& equal = key_equal(),
            const allocator_type& alloc = allocator_type()
        ) : hash(hash),
            equal(equal),
            alloc(alloc),
            buckets(nullptr),
            bucket_count_(0),
            count_(0),
            max_load(1.0F) {
            this->set_bucket_count(n);
        }

        constexpr hash_table(const size_type n, const allocator_type& alloc)
            : hash_table(n, hasher(), key_equal(), alloc) {}

        constexpr hash_table(
            const size_type n,
            const hasher& hash,
            const allocator_type& alloc
        ) : hash_table(n, hash, key_equal(), alloc) {}

        constexpr explicit hash_table(const allocator_type& alloc)
            : hash_table(0, hasher(), key_equal(), alloc) {}

        template<std::input_iterator InputIt>
        constexpr hash_table(
            InputIt first,
            InputIt last,
            const size_type n = 0,
            const hasher& hash = hasher(),
            const key_equal& equal = key_equal(),
            const allocator_type& alloc = allocator_type()
        ) : hash_table(n, hash, equal, alloc) {
            this->insert_from(std::move(first), std::move(last));
        }

        template<std::input_iterator InputIt>
        constexpr hash_table(
            InputIt first,
            InputIt last,
            const size_type n,
            const allocator_type& alloc
        ) : hash_table(
                std::move(first),
                std::move(last),
                n,
                hasher(),
                key_equal(),
                alloc
            ) {}

        template<std::input_iterator InputIt>
        constexpr hash_table(
            InputIt first,
            InputIt last,
            const size_type n,
            const hasher& hash,
            const allocator_type& alloc
        ) : hash_table(
                std::move(first),
                std::move(last),
                n,
                hash,
                key_equal(),
                alloc
            ) {}

        template<std::input_iterator InputIt>
        constexpr hash_table(
            InputIt first,
            InputIt last,
            const allocator_type& alloc
        ) : hash_table(std::move(first), std::move(last), 0, alloc) {}

        template<detail::hash_table::container_compatible_range<Key> R>
        constexpr hash_table(
            std::from_range_t,
            R&& range,
            const size_type n = 0,
            const hasher& hash = hasher(),
            const key_equal& equal = key_equal(),
            const allocator_type& alloc = allocator_type()
        ) : hash_table(n, hash, equal, alloc) {
            this->insert_range(std::forward<R>(range));
        }

        template<detail::hash_table::container_compatible_range<Key> R>
        constexpr hash_table(
            std::from_range_t,
            R&& range,
            const size_type n,
            const allocator_type& alloc
        ) : hash_table(
                std::from_range,
                std::forward<R>(range),
                n,
                hasher(),
                key_equal(),
                alloc
            ) {}

        template<detail::hash_table::container_compatible_range<Key> R>
        constexpr hash_table(
            std::from_range_t,
            R&& range,
            const size_type n,
            const hasher& hash,
            const allocator_type& alloc
        ) : hash_table(
                std::from_range,
                std::forward<R>(range),
                n,
                hash,
                key_equal(),
                alloc
            ) {}

        template<detail::hash_table::container_compatible_range<Key> R>
        constexpr hash_table(
            std::from_range_t,
            R&& range,
            const allocator_type& alloc
        ) : hash_table(
                std::from_range,
                std::forward<R>(range),
                0,
                alloc
            ) {}

        constexpr hash_table(
            const std::initializer_list<value_type> values,
            const size_type n = 0,
            const hasher& hash = hasher(),
            const key_equal& equal = key_equal(),
            const allocator_type& alloc = allocator_type()
        ) : hash_table(n, hash, equal, alloc) {
            this->insert_from(values.begin(), values.end());
        }

        constexpr hash_table(
            const std::initializer_list<value_type> values,
            const size_type n,
            const allocator_type& alloc
        ) : hash_table(values, n, hasher(), key_equal(), alloc) {}

        constexpr hash_table(
            const std::initializer_list<value_type> values,
            const size_type n,
            const hasher& hash,
            const allocator_type& alloc
        ) : hash_table(values, n, hash, key_equal(), alloc) {}

        // `type_identity_t` keeps a number of buckets from being deduced as the
        // allocator's type.
        constexpr hash_table(
            const std::initializer_list<value_type> values,
            const std::type_identity_t<allocator_type>& alloc
        ) : hash_table(values, 0, alloc) {}

        constexpr hash_table(const hash_table& other)
            : hash_table(
                other,
                alloc_traits::select_on_container_copy_construction(
                    other.alloc
                )
            ) {}

        constexpr hash_table(
            const hash_table& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : hash_table(0, other.hash, other.equal, alloc) {
            this->clone_nodes(other);
        }

        // Copies the function objects, so that `other` can still be used.
        constexpr hash_table(hash_table&& other) noexcept(
            std::is_nothrow_copy_constructible_v<hasher> &&
            std::is_nothrow_copy_constructible_v<key_equal>
        ) : hash_table(
                0,
                other.hash,
                other.equal,
                std::move(other.alloc)
            ) {
            this->swap_nodes(other);
        }

        // Takes `other`'s nodes if `alloc` can free them, and otherwise moves
        // its elements one by one. Either way, `other` is left empty.
        constexpr hash_table(
            hash_table&& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : hash_table(0, other.hash, other.equal, alloc) {
            if constexpr (alloc_traits::is_always_equal::value) {
                this->swap_nodes(other);
            } else if (this->alloc == other.alloc) {
                this->swap_nodes(other);
            } else {
                // Moved-from elements may no longer match their hashes, so
                // don't keep any.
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
        constexpr ~hash_table() { this->reset(); }

        // ── Operators ───────────────────────────────────────────────────────
        // If copying an element throws, this table is unchanged.
        constexpr auto operator=(const hash_table& other) -> hash_table& {
            if (this == std::addressof(other)) {
                return *this;
            }

            constexpr bool propagate =
                alloc_traits::propagate_on_container_copy_assignment::value;

            hash_table copy(
                other,
                propagate ? other.alloc : this->alloc
            );
            this->reset();
            this->hash = other.hash;
            this->equal = other.equal;
            if constexpr (propagate) {
                this->alloc = other.alloc;
            }
            this->swap_nodes(copy);
            return *this;
        }

        constexpr auto operator=(hash_table&& other) noexcept(
            alloc_traits::is_always_equal::value &&
            std::is_nothrow_move_assignable_v<hasher> &&
            std::is_nothrow_move_assignable_v<key_equal>
        ) -> hash_table& {
            if (this == std::addressof(other)) {
                return *this;
            }

            if constexpr (
                alloc_traits::propagate_on_container_move_assignment::value
            ) {
                this->reset();
                this->alloc = std::move(other.alloc);
            } else if constexpr (!alloc_traits::is_always_equal::value) {
                if (this->alloc != other.alloc) {
                    // This allocator can't free `other`'s nodes, so move the
                    // elements one by one.
                    hash_table moved(std::move(other), this->alloc);
                    this->reset();
                    this->hash = std::move(other.hash);
                    this->equal = std::move(other.equal);
                    this->swap_nodes(moved);
                    return *this;
                }
            }

            this->reset();
            this->hash = std::move(other.hash);
            this->equal = std::move(other.equal);
            this->swap_nodes(other);
            return *this;
        }

        constexpr auto operator=(
            const std::initializer_list<value_type> values
        ) -> hash_table& {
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
        constexpr auto hash_function() const -> hasher { return this->hash; }

        [[nodiscard]]
        constexpr auto key_eq() const -> key_equal { return this->equal; }

        // Iterators visit the elements in no particular order.
        [[nodiscard]]
        constexpr auto begin() const noexcept -> const_iterator {
            return const_iterator(this->head.next);
        }

        [[nodiscard]]
        constexpr auto cbegin() const noexcept -> const_iterator {
            return this->begin();
        }

        [[nodiscard]]
        constexpr auto end() const noexcept -> const_iterator {
            return const_iterator(nullptr);
        }

        [[nodiscard]]
        constexpr auto cend() const noexcept -> const_iterator {
            return this->end();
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
                ) / sizeof(table_node)
            );
        }

        // Inserting does nothing if an equal key is already here. It returns
        // the element with that key, and whether it was inserted. If
        // inserting one element throws, the table is unchanged.
        template<typename... Args>
        constexpr auto emplace(Args&&... args) -> std::pair<iterator, bool> {
            node_type made(
                this->make_node(std::forward<Args>(args)...),
                this->alloc
            );
            return this->insert_node(made);
        }

        // A key can only go in one bucket, so hints make no difference. They
        // are here for code that works with any associative container.
        template<typename... Args>
        constexpr auto emplace_hint(
            const const_iterator,
            Args&&... args
        ) -> iterator {
            return this->emplace(std::forward<Args>(args)...).first;
        }

        constexpr auto insert(
            const value_type& value
        ) -> std::pair<iterator, bool> {
            return this->insert_key(value);
        }

        constexpr auto insert(
            value_type&& value
        ) -> std::pair<iterator, bool> {
            return this->insert_key(std::move(value));
        }

        // Only makes an element from `key` if it will be inserted. The
        // element must have the same hash as `key`.
        template<typename K>
        requires detail::hash_table::transparent<Hash, Pred>
        constexpr auto insert(K&& key) -> std::pair<iterator, bool> {
            return this->insert_key(std::forward<K>(key));
        }

        constexpr auto insert(
            const const_iterator,
            const value_type& value
        ) -> iterator {
            return this->insert_key(value).first;
        }

        constexpr auto insert(
            const const_iterator,
            value_type&& value
        ) -> iterator {
            return this->insert_key(std::move(value)).first;
        }

        template<typename K>
        requires detail::hash_table::transparent_key<
            K,
            Hash,
            Pred,
            const_iterator
        >
        constexpr auto insert(const const_iterator, K&& key) -> iterator {
            return this->insert_key(std::forward<K>(key)).first;
        }

        template<std::input_iterator InputIt>
        constexpr void insert(InputIt first, InputIt last) {
            this->insert_from(std::move(first), std::move(last));
        }

        constexpr void insert(const std::initializer_list<value_type> values) {
            this->insert_from(values.begin(), values.end());
        }

        template<detail::hash_table::container_compatible_range<Key> R>
        constexpr void insert_range(R&& range) {
            this->insert_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        // Inserts an extracted node, whose allocator must equal this table's.
        // If its key is already here, the node is handed back.
        constexpr auto insert(node_type&& node) -> insert_return_type {
            if (node.empty()) {
                return {this->end(), false, node_type()};
            }

            const auto [position, inserted] = this->insert_node(node);
            return {position, inserted, std::move(node)};
        }

        // Leaves the node in `node` if its key is already here.
        constexpr auto insert(
            const const_iterator,
            node_type&& node
        ) -> iterator {
            if (node.empty()) {
                return this->end();
            }
            return this->insert_node(node).first;
        }

        // Takes the element at `position`, which must exist, out of the table
        // without copying or moving it.
        [[nodiscard]]
        constexpr auto extract(const const_iterator position) -> node_type {
            return this->extract_after(this->node_before(position.node_));
        }

        // Returns an empty node if `key` isn't here.
        [[nodiscard]]
        constexpr auto extract(const key_type& key) -> node_type {
            return this->extract_key(key);
        }

        template<typename K>
        requires detail::hash_table::transparent_key<
            K,
            Hash,
            Pred,
            const_iterator
        >
        [[nodiscard]]
        constexpr auto extract(K&& key) -> node_type {
            return this->extract_key(key);
        }

        // Moves the nodes of `source` whose keys aren't here into this table.
        // The two tables' allocators must be equal.
        template<typename OtherHash, typename OtherPred>
        constexpr void merge(
            hash_table<Key, OtherHash, OtherPred, Allocator>& source
        ) {
            node_base* previous = &source.head;
            while (previous->has_next()) {
                node_base* const node = previous->next;
                const size_type hash = this->hash_of(value_of(node));
                if (this->find_node(value_of(node), hash) != nullptr) {
                    previous = node;
                    continue;
                }

                // Growing may throw, so do it while `source` has the node.
                this->grow_for(this->count_ + 1);
                source.detach_after(previous);
                node->hash = hash;
                this->link(node);
                ++this->count_;
            }
        }

        template<typename OtherHash, typename OtherPred>
        constexpr void merge(
            hash_table<Key, OtherHash, OtherPred, Allocator>&& source
        ) {
            this->merge(source);
        }

        // Removes the element at `position`, which must exist, and returns
        // the one after it.
        constexpr auto erase(
            const const_iterator position
        ) noexcept -> iterator {
            node_base* const previous = this->node_before(position.node_);
            this->free_node(this->detach_after(previous));
            return iterator(previous->next);
        }

        // Removes the elements of `[first, last)`, and returns `last`.
        constexpr auto erase(
            const const_iterator first,
            const const_iterator last
        ) noexcept -> iterator {
            if (first == last) {
                return last;
            }

            node_base* const previous = this->node_before(first.node_);
            while (previous->next != last.node_) {
                this->free_node(this->detach_after(previous));
            }
            return last;
        }

        // Removes the element equal to `key`, and returns how many were
        // removed.
        constexpr auto erase(const key_type& key) -> size_type {
            return this->erase_key(key);
        }

        template<typename K>
        requires detail::hash_table::transparent_key<
            K,
            Hash,
            Pred,
            const_iterator
        >
        constexpr auto erase(K&& key) -> size_type {
            return this->erase_key(key);
        }

        constexpr void swap(hash_table& other) noexcept(
            alloc_traits::is_always_equal::value &&
            std::is_nothrow_swappable_v<hasher> &&
            std::is_nothrow_swappable_v<key_equal>
        ) {
            using std::swap;
            swap(this->hash, other.hash);
            swap(this->equal, other.equal);
            if constexpr (alloc_traits::propagate_on_container_swap::value) {
                swap(this->alloc, other.alloc);
            }
            this->swap_nodes(other);
        }

        // Keeps the buckets. Only those with elements are emptied, so this
        // takes no longer when there are many more.
        constexpr void clear() noexcept {
            node_base* node = std::exchange(this->head.next, nullptr);
            while (node != nullptr) {
                this->buckets[this->index_of(node->hash)] = nullptr;
                this->free_node(std::exchange(node, node->next));
            }
            this->count_ = 0;
        }

        // Each of these lookups also takes anything that the hash function
        // and key comparison can use as a key, if they are both transparent.
        [[nodiscard]]
        constexpr auto find(const key_type& key) const -> const_iterator {
            return const_iterator(this->find_node(key));
        }

        template<typename K>
        requires detail::hash_table::transparent<Hash, Pred>
        [[nodiscard]]
        constexpr auto find(const K& key) const -> const_iterator {
            return const_iterator(this->find_node(key));
        }

        [[nodiscard]]
        constexpr auto count(const key_type& key) const -> size_type {
            return this->contains(key) ? 1 : 0;
        }

        template<typename K>
        requires detail::hash_table::transparent<Hash, Pred>
        [[nodiscard]]
        constexpr auto count(const K& key) const -> size_type {
            return this->contains(key) ? 1 : 0;
        }

        [[nodiscard]]
        constexpr auto contains(const key_type& key) const -> bool {
            return this->find_node(key) != nullptr;
        }

        template<typename K>
        requires detail::hash_table::transparent<Hash, Pred>
        [[nodiscard]]
        constexpr auto contains(const K& key) const -> bool {
            return this->find_node(key) != nullptr;
        }

        // The element equal to `key`, as a first and last position. Both are
        // the end if there is none.
        [[nodiscard]]
        constexpr auto equal_range(
            const key_type& key
        ) const -> std::pair<const_iterator, const_iterator> {
            const const_iterator first = this->find(key);
            return {first, first == this->end() ? first : std::next(first)};
        }

        template<typename K>
        requires detail::hash_table::transparent<Hash, Pred>
        [[nodiscard]]
        constexpr auto equal_range(
            const K& key
        ) const -> std::pair<const_iterator, const_iterator> {
            const const_iterator first = this->find(key);
            return {first, first == this->end() ? first : std::next(first)};
        }

        [[nodiscard]]
        constexpr auto bucket_count() const noexcept -> size_type {
            return this->bucket_count_;
        }

        // The largest power of two that the allocator could provide.
        [[nodiscard]]
        constexpr auto max_bucket_count() const noexcept -> size_type {
            return std::bit_floor(
                std::min<size_type>(
                    bucket_alloc_traits::max_size(
                        bucket_allocator_type(this->alloc)
                    ),
                    static_cast<size_type>(
                        std::numeric_limits<difference_type>::max()
                    ) / sizeof(bucket_type)
                )
            );
        }

        // How many elements are in bucket `n`, which must exist.
        [[nodiscard]]
        constexpr auto bucket_size(const size_type n) const -> size_type {
            return static_cast<size_type>(
                std::distance(this->begin(n), this->end(n))
            );
        }

        // The bucket that `key` is in, or would be in if it were here. There
        // must be some buckets.
        [[nodiscard]]
        constexpr auto bucket(const key_type& key) const -> size_type {
            return this->index_of(this->hash_of(key));
        }

        template<typename K>
        requires detail::hash_table::transparent<Hash, Pred>
        [[nodiscard]]
        constexpr auto bucket(const K& key) const -> size_type {
            return this->index_of(this->hash_of(key));
        }

        // The elements in bucket `n`, which must exist.
        [[nodiscard]]
        constexpr auto begin(
            const size_type n
        ) const -> const_local_iterator {
            const node_base* const previous = this->buckets[n];
            return const_local_iterator(
                previous == nullptr ? nullptr : previous->next,
                this->bucket_count_
            );
        }

        [[nodiscard]]
        constexpr auto cbegin(
            const size_type n
        ) const -> const_local_iterator {
            return this->begin(n);
        }

        [[nodiscard]]
        constexpr auto end(const size_type) const -> const_local_iterator {
            return const_local_iterator(nullptr, this->bucket_count_);
        }

        [[nodiscard]]
        constexpr auto cend(const size_type n) const -> const_local_iterator {
            return this->end(n);
        }

        // The average number of elements in a bucket.
        [[nodiscard]]
        constexpr auto load_factor() const noexcept -> float {
            if (this->bucket_count_ == 0) {
                return 0.0F;
            }
            return static_cast<float>(this->count_) /
                static_cast<float>(this->bucket_count_);
        }

        [[nodiscard]]
        constexpr auto max_load_factor() const noexcept -> float {
            return this->max_load;
        }

        // `factor` must be positive. If there are now too few buckets, the
        // next insertion adds more.
        constexpr void max_load_factor(const float factor) {
            this->max_load = factor;
        }

        // Changes the number of buckets to the least that is at least `n` and
        // enough for the elements here. This may be fewer than before.
        constexpr void rehash(const size_type n) {
            this->set_bucket_count(
                this->empty()
                    ? n
                    : std::max({
                        n,
                        this->least_buckets(this->count_),
                        size_type(1)
                    })
            );
        }

        // Changes the number of buckets to suit `count` elements, so that
        // there is no rehashing until there are more.
        constexpr void reserve(const size_type count) {
            this->rehash(this->least_buckets(count));
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    template<
        std::input_iterator InputIt,
        detail::hash_table::hash_like Hash =
            std::hash<std::iter_value_t<InputIt>>,
        typename Pred = std::equal_to<std::iter_value_t<InputIt>>,
        detail::hash_table::allocator_like Alloc =
            std::allocator<std::iter_value_t<InputIt>>
    >
    requires (!detail::hash_table::allocator_like<Pred>)
    hash_table(
        InputIt,
        InputIt,
        std::size_t = 0,
        Hash = Hash(),
        Pred = Pred(),
        Alloc = Alloc()
    ) -> hash_table<std::iter_value_t<InputIt>, Hash, Pred, Alloc>;

    template<
        std::input_iterator InputIt,
        detail::hash_table::allocator_like Alloc
    >
    hash_table(InputIt, InputIt, std::size_t, Alloc)
        -> hash_table<
            std::iter_value_t<InputIt>,
            std::hash<std::iter_value_t<InputIt>>,
            std::equal_to<std::iter_value_t<InputIt>>,
            Alloc
        >;

    template<
        std::input_iterator InputIt,
        detail::hash_table::hash_like Hash,
        detail::hash_table::allocator_like Alloc
    >
    hash_table(InputIt, InputIt, std::size_t, Hash, Alloc)
        -> hash_table<
            std::iter_value_t<InputIt>,
            Hash,
            std::equal_to<std::iter_value_t<InputIt>>,
            Alloc
        >;

    template<
        std::input_iterator InputIt,
        detail::hash_table::allocator_like Alloc
    >
    hash_table(InputIt, InputIt, Alloc)
        -> hash_table<
            std::iter_value_t<InputIt>,
            std::hash<std::iter_value_t<InputIt>>,
            std::equal_to<std::iter_value_t<InputIt>>,
            Alloc
        >;

    template<
        std::ranges::input_range R,
        detail::hash_table::hash_like Hash =
            std::hash<std::ranges::range_value_t<R>>,
        typename Pred = std::equal_to<std::ranges::range_value_t<R>>,
        detail::hash_table::allocator_like Alloc =
            std::allocator<std::ranges::range_value_t<R>>
    >
    requires (!detail::hash_table::allocator_like<Pred>)
    hash_table(
        std::from_range_t,
        R&&,
        std::size_t = 0,
        Hash = Hash(),
        Pred = Pred(),
        Alloc = Alloc()
    ) -> hash_table<std::ranges::range_value_t<R>, Hash, Pred, Alloc>;

    template<
        std::ranges::input_range R,
        detail::hash_table::allocator_like Alloc
    >
    hash_table(std::from_range_t, R&&, std::size_t, Alloc)
        -> hash_table<
            std::ranges::range_value_t<R>,
            std::hash<std::ranges::range_value_t<R>>,
            std::equal_to<std::ranges::range_value_t<R>>,
            Alloc
        >;

    template<
        std::ranges::input_range R,
        detail::hash_table::hash_like Hash,
        detail::hash_table::allocator_like Alloc
    >
    hash_table(std::from_range_t, R&&, std::size_t, Hash, Alloc)
        -> hash_table<
            std::ranges::range_value_t<R>,
            Hash,
            std::equal_to<std::ranges::range_value_t<R>>,
            Alloc
        >;

    template<
        std::ranges::input_range R,
        detail::hash_table::allocator_like Alloc
    >
    hash_table(std::from_range_t, R&&, Alloc)
        -> hash_table<
            std::ranges::range_value_t<R>,
            std::hash<std::ranges::range_value_t<R>>,
            std::equal_to<std::ranges::range_value_t<R>>,
            Alloc
        >;

    template<
        typename Key,
        detail::hash_table::hash_like Hash = std::hash<Key>,
        typename Pred = std::equal_to<Key>,
        detail::hash_table::allocator_like Alloc = std::allocator<Key>
    >
    requires (!detail::hash_table::allocator_like<Pred>)
    hash_table(
        std::initializer_list<Key>,
        std::size_t = 0,
        Hash = Hash(),
        Pred = Pred(),
        Alloc = Alloc()
    ) -> hash_table<Key, Hash, Pred, Alloc>;

    template<
        typename Key,
        detail::hash_table::allocator_like Alloc
    >
    hash_table(std::initializer_list<Key>, std::size_t, Alloc)
        -> hash_table<Key, std::hash<Key>, std::equal_to<Key>, Alloc>;

    template<
        typename Key,
        detail::hash_table::hash_like Hash,
        detail::hash_table::allocator_like Alloc
    >
    hash_table(std::initializer_list<Key>, std::size_t, Hash, Alloc)
        -> hash_table<Key, Hash, std::equal_to<Key>, Alloc>;

    template<
        typename Key,
        detail::hash_table::allocator_like Alloc
    >
    hash_table(std::initializer_list<Key>, Alloc)
        -> hash_table<Key, std::hash<Key>, std::equal_to<Key>, Alloc>;

    // ── Operators ───────────────────────────────────────────────────────────
    // Tables are equal if they hold the same elements, whatever their order.
    // Both must use hash functions and key comparisons that agree.
    template<typename Key, typename Hash, typename Pred, typename Allocator>
    requires std::equality_comparable<Key>
    [[nodiscard]]
    constexpr auto operator==(
        const hash_table<Key, Hash, Pred, Allocator>& lhs,
        const hash_table<Key, Hash, Pred, Allocator>& rhs
    ) -> bool {
        return lhs.size() == rhs.size() &&
            std::all_of(
                lhs.begin(),
                lhs.end(),
                [&](const Key& key) {
                    const auto it = rhs.find(key);
                    return it != rhs.end() && *it == key;
                }
            );
    }

    // ── Functions ───────────────────────────────────────────────────────────
    template<typename Key, typename Hash, typename Pred, typename Allocator>
    constexpr void swap(
        hash_table<Key, Hash, Pred, Allocator>& lhs,
        hash_table<Key, Hash, Pred, Allocator>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }

    // Removes every element for which `pred` is true, and returns how many.
    template<
        typename Key,
        typename Hash,
        typename Pred,
        typename Allocator,
        typename Predicate
    >
    constexpr auto erase_if(
        hash_table<Key, Hash, Pred, Allocator>& container,
        Predicate pred
    ) -> typename hash_table<Key, Hash, Pred, Allocator>::size_type {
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
    template<
        typename Key,
        typename Hash = std::hash<Key>,
        typename Pred = std::equal_to<Key>
    >
    using hash_table = containers::hash_table<
        Key,
        Hash,
        Pred,
        std::pmr::polymorphic_allocator<Key>
    >;
} // namespace containers::pmr

#endif // #ifndef CONTAINERS_HASH_TABLE_HPP
