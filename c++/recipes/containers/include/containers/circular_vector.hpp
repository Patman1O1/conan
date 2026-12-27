#ifndef CONTAINERS_CIRCULAR_VECTOR_HPP
#define CONTAINERS_CIRCULAR_VECTOR_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <compare>
#include <concepts>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <memory_resource>
#include <ranges>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>

// Local Includes
#include "containers/detail/circular_vector/concepts.hpp"
#include "containers/detail/circular_vector/iterator.hpp"
#include "containers/detail/synth_three_way_fn.hpp"

namespace containers {
    // ── `class circular_vector` Definition ──────────────────────────────────
    // A growable vector whose first element can be in any slot of its buffer.
    // It has the interface of C++26's `std::vector<T, Allocator>` (without
    // `std::vector<bool>`'s packed-bits specialization), and can also add and
    // remove elements at the front in constant time.
    //
    // The elements can wrap around the end of the buffer, so they aren't
    // contiguous: iterators are random access only, and there is no `data()`.
    // `make_contiguous()` gives a pointer to them all.
    //
    // Adding an element to a full vector grows it, as in `std::vector`.
    // `push_back_overwrite()` replaces the oldest element instead.
    //
    // Whenever growing needs a new buffer, the new elements are built there
    // first, while the old ones are still in place, so arguments that refer
    // into the vector (`v.push_back(v[0])`) stay valid. The old elements are
    // then moved across if their move constructor can't throw, and copied
    // otherwise, so a failure leaves the vector as it was.
    //
    // Inserting and erasing invalidate the same iterators and references as
    // in `std::vector`. The methods that add or remove at the front, which it
    // doesn't have, invalidate every iterator, but references to the other
    // elements stay valid unless the vector grows.
    template<typename T, typename Allocator = std::allocator<T>>
    class circular_vector {
        static_assert(
            std::is_same_v<typename Allocator::value_type, T>,
            "containers::circular_vector: Allocator::value_type must be T"
        );

    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        using allocator_type = Allocator;

        using size_type = std::size_t;

        using difference_type = std::ptrdiff_t;

        using reference = value_type&;

        using const_reference = const value_type&;

        using pointer = std::allocator_traits<allocator_type>::pointer;

        using const_pointer =
            std::allocator_traits<allocator_type>::const_pointer;

        using iterator = detail::circular_vector::iterator<T, false>;

        using const_iterator = detail::circular_vector::iterator<T, true>;

        using reverse_iterator = std::reverse_iterator<iterator>;

        using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using alloc_traits = std::allocator_traits<allocator_type>;

        // ── `struct temporary_value` Definition ─────────────────────────────
        // A value made with the vector's allocator, as `std::vector` makes
        // the temporary it needs when inserting in the middle.
        struct temporary_value {
            // ── Fields ──────────────────────────────────────────────────────
            allocator_type& alloc;

            union {
                value_type value;
            };

            // ── Constructors ────────────────────────────────────────────────
            template<typename... Args>
            constexpr explicit temporary_value(
                allocator_type& alloc,
                Args&&... args
            ) : alloc(alloc) {
                alloc_traits::construct(
                    this->alloc,
                    std::addressof(this->value),
                    std::forward<Args>(args)...
                );
            }

            temporary_value(const temporary_value&) = delete;

            // ── Destructor ──────────────────────────────────────────────────
            constexpr ~temporary_value() {
                alloc_traits::destroy(
                    this->alloc,
                    std::addressof(this->value)
                );
            }

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(
                const temporary_value&
            ) -> temporary_value& = delete;
        };

        // ── Fields ──────────────────────────────────────────────────────────
        [[no_unique_address]]
        allocator_type alloc;

        // Null when `cap` is 0.
        pointer buffer;

        // The slot holding the first element. Always less than `cap`, or 0
        // when `cap` is.
        size_type start;

        size_type sz;

        size_type cap;

        // ── Methods (Private) ───────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto raw() const noexcept -> value_type* {
            if (this->buffer == nullptr) {
                return nullptr;
            }
            return std::to_address(this->buffer);
        }

        // The slot `pos` slots after the first element's, wrapping around the
        // end of the buffer. `pos` must be at most `cap`.
        [[nodiscard]]
        constexpr auto slot(const size_type pos) const noexcept -> size_type {
            const size_type i = this->start + pos;
            return i >= this->cap ? i - this->cap : i;
        }

        // Where element `pos` is, or would be if the vector had that many.
        [[nodiscard]]
        constexpr auto address(
            const size_type pos
        ) const noexcept -> value_type* {
            return this->raw() + this->slot(pos);
        }

        [[nodiscard]]
        constexpr auto iterator_at(const size_type pos) noexcept -> iterator {
            return this->begin() + static_cast<difference_type>(pos);
        }

        [[nodiscard]]
        constexpr auto allocate(const size_type n) -> pointer {
            if (n > this->max_size()) {
                throw std::length_error("containers::circular_vector");
            }
            return alloc_traits::allocate(this->alloc, n);
        }

        constexpr void deallocate(
            const pointer p,
            const size_type n
        ) noexcept {
            if (p != nullptr) {
                alloc_traits::deallocate(this->alloc, p, n);
            }
        }

        template<typename... Args>
        constexpr void construct(value_type* const p, Args&&... args) {
            alloc_traits::construct(
                this->alloc,
                p,
                std::forward<Args>(args)...
            );
        }

        constexpr void destroy(
            value_type* first,
            value_type* const last
        ) noexcept {
            for (; first != last; ++first) {
                alloc_traits::destroy(this->alloc, first);
            }
        }

        // Destroys elements from the end until `n` are left.
        constexpr void truncate(const size_type n) noexcept {
            while (this->sz > n) {
                this->pop_back();
            }
        }

        // Destroys every element and frees the buffer, leaving the vector
        // empty with no capacity.
        constexpr void release() noexcept {
            this->clear();
            this->deallocate(this->buffer, this->cap);
            this->buffer = nullptr;
            this->cap = 0;
        }

        // Takes `other`'s buffer, which this vector's allocator must be able
        // to free. This vector must have no buffer of its own.
        constexpr void steal(circular_vector& other) noexcept {
            this->buffer = std::exchange(other.buffer, nullptr);
            this->start = std::exchange(other.start, 0);
            this->sz = std::exchange(other.sz, 0);
            this->cap = std::exchange(other.cap, 0);
        }

        // Constructs `n` elements from `where` on, calling `make(p)` to
        // construct each one at `p`. If one throws, destroys the ones made
        // so far and rethrows.
        template<typename Make>
        constexpr void construct_n(
            value_type* const where,
            const size_type n,
            Make&& make
        ) {
            value_type* p = where;
            try {
                for (; p != where + n; ++p) {
                    make(p);
                }
            } catch (...) {
                this->destroy(where, p);
                throw;
            }
        }

        // Moves elements `first` to `last` into raw memory at `dest`, or
        // copies them if their move constructor could throw and they can be
        // copied. If a copy throws, destroys the copies made so far and
        // rethrows, leaving the source untouched.
        constexpr void relocate(
            size_type first,
            const size_type last,
            value_type* dest
        ) {
            value_type* const where = dest;
            try {
                for (; first != last; ++first, ++dest) {
                    this->construct(
                        dest,
                        std::move_if_noexcept(*this->address(first))
                    );
                }
            } catch (...) {
                this->destroy(where, dest);
                throw;
            }
        }

        // The capacity to grow to so that `count` more elements fit: double
        // the current capacity, or just enough for them if that's more.
        [[nodiscard]]
        constexpr auto grown_capacity(
            const size_type count
        ) const -> size_type {
            const size_type max = this->max_size();
            if (count > max - this->sz) {
                throw std::length_error("containers::circular_vector");
            }
            if (this->cap >= max / 2) {
                return max;
            }
            return std::max(this->sz + count, 2 * this->cap);
        }

        // Moves the elements into a new buffer of `new_cap` slots, starting
        // from its first, with `count` new elements, made by `make(where)`,
        // between the first `pos` elements and the rest. `make` must
        // construct exactly `count` elements, and destroy any it made if it
        // throws.
        //
        // The new elements are made before the old ones move, so arguments
        // that refer into the vector stay valid. If anything throws, the
        // vector is unchanged.
        template<typename Make>
        constexpr void reallocate_with(
            const size_type new_cap,
            const size_type pos,
            const size_type count,
            Make&& make
        ) {
            const pointer new_buffer = this->allocate(new_cap);
            value_type* const new_first = std::to_address(new_buffer);

            try {
                make(new_first + pos);
            } catch (...) {
                this->deallocate(new_buffer, new_cap);
                throw;
            }

            try {
                this->relocate(0, pos, new_first);
            } catch (...) {
                this->destroy(new_first + pos, new_first + pos + count);
                this->deallocate(new_buffer, new_cap);
                throw;
            }

            try {
                this->relocate(pos, this->sz, new_first + pos + count);
            } catch (...) {
                this->destroy(new_first, new_first + pos + count);
                this->deallocate(new_buffer, new_cap);
                throw;
            }

            const size_type new_sz = this->sz + count;
            this->release();
            this->buffer = new_buffer;
            this->sz = new_sz;
            this->cap = new_cap;
        }

        // Makes room for `count` more elements.
        constexpr void make_room(const size_type count) {
            if (count > this->cap - this->sz) {
                this->reallocate_with(
                    this->grown_capacity(count),
                    this->sz,
                    0,
                    [](value_type*) {}
                );
            }
        }

        // Makes room for the elements of a range that can't be counted, if
        // it can at least estimate how many it has.
        template<typename R>
        constexpr void make_room_for([[maybe_unused]] R& range) {
#if defined(__cpp_lib_ranges_reserve_hint)
            if constexpr (std::ranges::approximately_sized_range<R&>) {
                this->make_room(
                    static_cast<size_type>(std::ranges::reserve_hint(range))
                );
            }
#endif
        }

        // Adds `n` elements at the end, calling `make(p)` to construct each
        // one at `p`. There must be room for them. If one throws, the vector
        // is unchanged.
        template<typename Make>
        constexpr void append_in_place(const size_type n, Make&& make) {
            const size_type old_sz = this->sz;
            try {
                while (this->sz != old_sz + n) {
                    make(this->address(this->sz));
                    ++this->sz;
                }
            } catch (...) {
                this->truncate(old_sz);
                throw;
            }
        }

        // Adds `n` elements before element `pos`, made by `make(p)`, if there
        // isn't room for them in this buffer, and returns whether it did. If
        // anything throws, the vector is unchanged.
        template<typename Make>
        constexpr auto grow_with(
            const size_type pos,
            const size_type n,
            Make&& make
        ) -> bool {
            if (n <= this->cap - this->sz) {
                return false;
            }
            this->reallocate_with(
                this->grown_capacity(n),
                pos,
                n,
                [&](value_type* const where) {
                    this->construct_n(where, n, make);
                }
            );
            return true;
        }

        // Adds `n` elements at the end, made by `make(p)`. If anything
        // throws, the vector is unchanged.
        template<typename Make>
        constexpr void append_with(const size_type n, Make&& make) {
            if (!this->grow_with(this->sz, n, make)) {
                this->append_in_place(n, make);
            }
        }

        // Adds `n` elements at the front, made by `make(p)` in order. If
        // anything throws, the vector is unchanged.
        template<typename Make>
        constexpr void prepend_with(const size_type n, Make&& make) {
            if (this->grow_with(0, n, make)) {
                return;
            }

            // The free slots just before the first element are the last ones
            // after it, going around the buffer.
            const size_type first = this->cap - n;
            size_type made = 0;
            try {
                for (; made != n; ++made) {
                    make(this->address(first + made));
                }
            } catch (...) {
                while (made != 0) {
                    --made;
                    alloc_traits::destroy(
                        this->alloc,
                        this->address(first + made)
                    );
                }
                throw;
            }
            this->start = this->slot(first);
            this->sz += n;
        }

        // Adds `n` elements before element `pos`, made by `make(p)`.
        template<typename Make>
        constexpr void insert_with(
            const size_type pos,
            const size_type n,
            Make&& make
        ) {
            if (!this->grow_with(pos, n, make)) {
                const size_type old_sz = this->sz;
                this->append_in_place(n, make);
                this->move_into_place(pos, old_sz);
            }
        }

        // Moves the elements from position `from` on, which were just added,
        // to before position `pos`.
        constexpr void move_into_place(
            const size_type pos,
            const size_type from
        ) {
            if (pos != from && from != this->sz) {
                std::rotate(
                    this->iterator_at(pos),
                    this->iterator_at(from),
                    this->end()
                );
            }
        }

        // Makes each element from the next value of `first`.
        template<typename It>
        [[nodiscard]]
        constexpr auto make_from(It& first) {
            return [this, &first](value_type* const p) {
                this->construct(p, *first);
                ++first;
            };
        }

        // Adds the elements of `[first, last)`, which can't be counted, at
        // the end. If reading or making one throws, removes those added.
        template<typename It, typename Sent>
        constexpr void append_uncounted(It first, const Sent last) {
            const size_type old_sz = this->sz;
            try {
                for (; first != last; ++first) {
                    this->emplace_back(*first);
                }
            } catch (...) {
                this->truncate(old_sz);
                throw;
            }
        }

        // Gives a vector with no buffer one of exactly `n` slots, and fills
        // it with elements made by `make(p)`. Never moves an element, so
        // they don't have to be movable.
        template<typename Make>
        constexpr void initialize_with(const size_type n, Make&& make) {
            if (n != 0) {
                this->buffer = this->allocate(n);
                this->cap = n;
                this->append_in_place(n, make);
            }
        }

        // Replaces the elements with the next `n` values of `first`.
        template<typename It>
        constexpr void assign_counted(It first, const size_type n) {
            if (n > this->cap) {
                // Build the new elements in a new buffer before letting go of
                // the old ones.
                circular_vector replacement(this->alloc);
                replacement.initialize_with(n, replacement.make_from(first));
                this->release();
                this->steal(replacement);
                return;
            }

            const size_type common = std::min(n, this->sz);
            for (size_type i = 0; i != common; ++i, ++first) {
                *this->address(i) = *first;
            }
            this->truncate(common);
            this->append_in_place(n - common, this->make_from(first));
        }

        // Replaces the elements with those of `[first, last)`, which can't be
        // counted.
        template<typename It, typename Sent>
        constexpr void assign_uncounted(It first, const Sent last) {
            size_type i = 0;
            for (; i != this->sz && first != last; ++i, ++first) {
                *this->address(i) = *first;
            }
            this->truncate(i);
            this->append_uncounted(std::move(first), last);
        }

        // Replaces the elements with those of `[first, last)`.
        template<typename It, typename Sent>
        constexpr void assign_from(It first, const Sent last) {
            if constexpr (detail::circular_vector::countable<It, Sent>) {
                const auto n = std::ranges::distance(first, last);
                this->assign_counted(
                    std::move(first),
                    static_cast<size_type>(n)
                );
            } else {
                this->assign_uncounted(std::move(first), last);
            }
        }

        // Resizes to `n` elements, making new ones with `make(p)`.
        template<typename Make>
        constexpr void resize_with(const size_type n, Make&& make) {
            if (n <= this->sz) {
                this->truncate(n);
            } else {
                this->append_with(n - this->sz, make);
            }
        }

        // Moves the first element to after the last. The vector must have a
        // free slot, which the element moves to before leaving its own.
        constexpr void move_front_to_back() {
            this->construct(
                this->address(this->sz),
                std::move(this->front())
            );
            alloc_traits::destroy(this->alloc, this->address(0));
            this->start = this->slot(1);
        }

        // Likewise, moves the last element to before the first.
        constexpr void move_back_to_front() {
            const size_type before = this->cap - 1;
            this->construct(this->address(before), std::move(this->back()));
            alloc_traits::destroy(this->alloc, this->address(this->sz - 1));
            this->start = this->slot(before);
        }

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr circular_vector() noexcept(noexcept(allocator_type()))
            : circular_vector(allocator_type()) {}

        constexpr explicit circular_vector(
            const allocator_type& alloc
        ) noexcept : alloc(alloc), buffer(nullptr), start(0), sz(0), cap(0) {}

        // `n` value-initialized elements.
        constexpr explicit circular_vector(
            const size_type n,
            const allocator_type& alloc = allocator_type()
        ) : circular_vector(alloc) {
            this->initialize_with(n, [&](value_type* const p) {
                this->construct(p);
            });
        }

        // `n` copies of `value`.
        constexpr circular_vector(
            const size_type n,
            const value_type& value,
            const allocator_type& alloc = allocator_type()
        ) : circular_vector(alloc) {
            this->initialize_with(n, [&](value_type* const p) {
                this->construct(p, value);
            });
        }

        template<std::input_iterator InputIt>
        constexpr circular_vector(
            InputIt first,
            InputIt last,
            const allocator_type& alloc = allocator_type()
        ) : circular_vector(alloc) {
            if constexpr (
                detail::circular_vector::countable<InputIt, InputIt>
            ) {
                const auto n = std::ranges::distance(first, last);
                this->initialize_with(
                    static_cast<size_type>(n),
                    this->make_from(first)
                );
            } else {
                this->append_uncounted(std::move(first), std::move(last));
            }
        }

        template<detail::circular_vector::container_compatible_range<T> R>
        constexpr circular_vector(
            std::from_range_t,
            R&& range,
            const allocator_type& alloc = allocator_type()
        ) : circular_vector(alloc) {
            if constexpr (detail::circular_vector::countable_range<R>) {
                const auto n = std::ranges::distance(range);
                auto first = std::ranges::begin(range);
                this->initialize_with(
                    static_cast<size_type>(n),
                    this->make_from(first)
                );
            } else {
                this->make_room_for(range);
                this->append_uncounted(
                    std::ranges::begin(range),
                    std::ranges::end(range)
                );
            }
        }

        constexpr circular_vector(
            const std::initializer_list<value_type> values,
            const allocator_type& alloc = allocator_type()
        ) : circular_vector(values.begin(), values.end(), alloc) {}

        constexpr circular_vector(const circular_vector& other)
            : circular_vector(
                other,
                alloc_traits::select_on_container_copy_construction(
                    other.alloc
                )
            ) {}

        constexpr circular_vector(
            const circular_vector& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : circular_vector(other.begin(), other.end(), alloc) {}

        constexpr circular_vector(circular_vector&& other) noexcept
            : alloc(std::move(other.alloc)),
              buffer(std::exchange(other.buffer, nullptr)),
              start(std::exchange(other.start, 0)),
              sz(std::exchange(other.sz, 0)),
              cap(std::exchange(other.cap, 0)) {}

        // Takes `other`'s buffer if `alloc` can free it, and otherwise moves
        // its elements one by one, leaving them moved-from in `other`.
        constexpr circular_vector(
            circular_vector&& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : circular_vector(alloc) {
            if (
                alloc_traits::is_always_equal::value ||
                this->alloc == other.alloc
            ) {
                this->steal(other);
            } else {
                auto first = std::make_move_iterator(other.begin());
                this->initialize_with(other.sz, this->make_from(first));
            }
        }

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~circular_vector() { this->release(); }

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(
            const circular_vector& other
        ) -> circular_vector& {
            if (this == std::addressof(other)) {
                return *this;
            }

            if constexpr (
                alloc_traits::propagate_on_container_copy_assignment::value
            ) {
                // The old buffer must be freed by the allocator that made it.
                if (
                    !alloc_traits::is_always_equal::value &&
                    this->alloc != other.alloc
                ) {
                    this->release();
                }
                this->alloc = other.alloc;
            }

            this->assign_from(other.begin(), other.end());
            return *this;
        }

        constexpr auto operator=(circular_vector&& other) noexcept(
            alloc_traits::propagate_on_container_move_assignment::value ||
            alloc_traits::is_always_equal::value
        ) -> circular_vector& {
            if (this == std::addressof(other)) {
                return *this;
            }

            if constexpr (
                alloc_traits::propagate_on_container_move_assignment::value
            ) {
                this->release();
                this->alloc = std::move(other.alloc);
                this->steal(other);
            } else if (
                alloc_traits::is_always_equal::value ||
                this->alloc == other.alloc
            ) {
                this->release();
                this->steal(other);
            } else {
                // This allocator can't free `other`'s buffer, so move the
                // elements one by one.
                this->assign_from(
                    std::make_move_iterator(other.begin()),
                    std::make_move_iterator(other.end())
                );
            }
            return *this;
        }

        constexpr auto operator=(
            const std::initializer_list<value_type> values
        ) -> circular_vector& {
            this->assign_from(values.begin(), values.end());
            return *this;
        }

        // Wraps around: `vec[vec.size() + i]` is `vec[i]`. The vector must
        // not be empty.
        [[nodiscard]]
        constexpr auto operator[](const size_type pos) noexcept -> reference {
            return *this->address(pos < this->sz ? pos : pos % this->sz);
        }

        [[nodiscard]]
        constexpr auto operator[](
            const size_type pos
        ) const noexcept -> const_reference {
            return *this->address(pos < this->sz ? pos : pos % this->sz);
        }

        // ── Methods ─────────────────────────────────────────────────────────
        constexpr void assign(const size_type n, const value_type& value) {
            if (n > this->cap) {
                // `value` may be an element, so copy it before letting go of
                // the old buffer.
                circular_vector replacement(n, value, this->alloc);
                this->release();
                this->steal(replacement);
                return;
            }

            // Shrink last, since `value` may be one of the elements removed.
            const size_type common = std::min(n, this->sz);
            for (size_type i = 0; i != common; ++i) {
                *this->address(i) = value;
            }
            this->resize(n, value);
        }

        template<std::input_iterator InputIt>
        constexpr void assign(InputIt first, InputIt last) {
            this->assign_from(std::move(first), std::move(last));
        }

        constexpr void assign(const std::initializer_list<value_type> values) {
            this->assign_from(values.begin(), values.end());
        }

        template<detail::circular_vector::container_compatible_range<T> R>
        constexpr void assign_range(R&& range) {
            if constexpr (detail::circular_vector::countable_range<R>) {
                const auto n = std::ranges::distance(range);
                this->assign_counted(
                    std::ranges::begin(range),
                    static_cast<size_type>(n)
                );
            } else {
                this->assign_uncounted(
                    std::ranges::begin(range),
                    std::ranges::end(range)
                );
            }
        }

        [[nodiscard]]
        constexpr auto get_allocator() const noexcept -> allocator_type {
            return this->alloc;
        }

        // Unlike `operator[]`, doesn't wrap: an index of `size()` or more
        // throws.
        [[nodiscard]]
        constexpr auto at(const size_type pos) -> reference {
            if (pos >= this->sz) [[unlikely]] {
                throw std::out_of_range("containers::circular_vector::at");
            }
            return *this->address(pos);
        }

        [[nodiscard]]
        constexpr auto at(const size_type pos) const -> const_reference {
            if (pos >= this->sz) [[unlikely]] {
                throw std::out_of_range("containers::circular_vector::at");
            }
            return *this->address(pos);
        }

        // Only a non-empty vector has a first element.
        [[nodiscard]]
        constexpr auto front() noexcept -> reference {
            return *this->address(0);
        }

        [[nodiscard]]
        constexpr auto front() const noexcept -> const_reference {
            return *this->address(0);
        }

        // Only a non-empty vector has a last element.
        [[nodiscard]]
        constexpr auto back() noexcept -> reference {
            return *this->address(this->sz - 1);
        }

        [[nodiscard]]
        constexpr auto back() const noexcept -> const_reference {
            return *this->address(this->sz - 1);
        }

        [[nodiscard]]
        constexpr auto begin() noexcept -> iterator {
            return iterator(this->raw(), this->cap, this->start, 0);
        }

        [[nodiscard]]
        constexpr auto begin() const noexcept -> const_iterator {
            return const_iterator(this->raw(), this->cap, this->start, 0);
        }

        [[nodiscard]]
        constexpr auto cbegin() const noexcept -> const_iterator {
            return this->begin();
        }

        [[nodiscard]]
        constexpr auto end() noexcept -> iterator {
            return this->begin() + static_cast<difference_type>(this->sz);
        }

        [[nodiscard]]
        constexpr auto end() const noexcept -> const_iterator {
            return this->begin() + static_cast<difference_type>(this->sz);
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
            return this->sz == 0;
        }

        [[nodiscard]]
        constexpr auto size() const noexcept -> size_type {
            return this->sz;
        }

        // The most elements the allocator could provide, and that pointer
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

        // Makes room for at least `n` elements. If moving the elements
        // across throws, the vector is unchanged.
        constexpr void reserve(const size_type n) {
            if (n > this->max_size()) {
                throw std::length_error(
                    "containers::circular_vector::reserve"
                );
            }
            if (n <= this->cap) {
                return;
            }
            this->reallocate_with(n, this->sz, 0, [](value_type*) {});
        }

        [[nodiscard]]
        constexpr auto capacity() const noexcept -> size_type {
            return this->cap;
        }

        // Frees unused capacity, moving the elements into a buffer that fits
        // them exactly.
        constexpr void shrink_to_fit() {
            if (this->cap == this->sz) {
                return;
            }
            if (this->sz == 0) {
                this->release();
                return;
            }
            this->reallocate_with(this->sz, this->sz, 0, [](value_type*) {});
        }

        constexpr void clear() noexcept {
            this->truncate(0);
            this->start = 0;
        }

        constexpr auto insert(
            const const_iterator position,
            const value_type& value
        ) -> iterator {
            return this->emplace(position, value);
        }

        constexpr auto insert(
            const const_iterator position,
            value_type&& value
        ) -> iterator {
            return this->emplace(position, std::move(value));
        }

        constexpr auto insert(
            const const_iterator position,
            const size_type n,
            const value_type& value
        ) -> iterator {
            const auto pos = static_cast<size_type>(position - this->cbegin());
            this->insert_with(pos, n, [&](value_type* const p) {
                this->construct(p, value);
            });
            return this->iterator_at(pos);
        }

        template<std::input_iterator InputIt>
        constexpr auto insert(
            const const_iterator position,
            InputIt first,
            InputIt last
        ) -> iterator {
            const auto pos = static_cast<size_type>(position - this->cbegin());
            if constexpr (
                detail::circular_vector::countable<InputIt, InputIt>
            ) {
                const auto n = std::ranges::distance(first, last);
                this->insert_with(
                    pos,
                    static_cast<size_type>(n),
                    this->make_from(first)
                );
            } else {
                const size_type old_sz = this->sz;
                this->append_uncounted(std::move(first), std::move(last));
                this->move_into_place(pos, old_sz);
            }
            return this->iterator_at(pos);
        }

        constexpr auto insert(
            const const_iterator position,
            const std::initializer_list<value_type> values
        ) -> iterator {
            return this->insert(position, values.begin(), values.end());
        }

        template<detail::circular_vector::container_compatible_range<T> R>
        constexpr auto insert_range(
            const const_iterator position,
            R&& range
        ) -> iterator {
            const auto pos = static_cast<size_type>(position - this->cbegin());
            if constexpr (detail::circular_vector::countable_range<R>) {
                const auto n = std::ranges::distance(range);
                auto first = std::ranges::begin(range);
                this->insert_with(
                    pos,
                    static_cast<size_type>(n),
                    this->make_from(first)
                );
            } else {
                const size_type old_sz = this->sz;
                this->append_range(std::forward<R>(range));
                this->move_into_place(pos, old_sz);
            }
            return this->iterator_at(pos);
        }

        template<typename... Args>
        constexpr auto emplace(
            const const_iterator position,
            Args&&... args
        ) -> iterator {
            const auto pos = static_cast<size_type>(position - this->cbegin());

            if (this->sz == this->cap) {
                this->reallocate_with(
                    this->grown_capacity(1),
                    pos,
                    1,
                    [&](value_type* const where) {
                        this->construct(where, std::forward<Args>(args)...);
                    }
                );
            } else if (pos == this->sz) {
                this->emplace_back(std::forward<Args>(args)...);
            } else {
                // The arguments may refer to elements that shifting would
                // move, so make the new value first.
                temporary_value made(this->alloc, std::forward<Args>(args)...);
                this->emplace_back(std::move(this->back()));
                std::move_backward(
                    this->iterator_at(pos),
                    this->end() - 2,
                    this->end() - 1
                );
                *this->address(pos) = std::move(made.value);
            }
            return this->iterator_at(pos);
        }

        template<typename... Args>
        constexpr auto emplace_back(Args&&... args) -> reference {
            if (this->sz == this->cap) {
                this->reallocate_with(
                    this->grown_capacity(1),
                    this->sz,
                    1,
                    [&](value_type* const where) {
                        this->construct(where, std::forward<Args>(args)...);
                    }
                );
            } else {
                this->construct(
                    this->address(this->sz),
                    std::forward<Args>(args)...
                );
                ++this->sz;
            }
            return this->back();
        }

        constexpr void push_back(const value_type& value) {
            this->emplace_back(value);
        }

        constexpr void push_back(value_type&& value) {
            this->emplace_back(std::move(value));
        }

        // If anything throws, the vector's elements are unchanged.
        template<detail::circular_vector::container_compatible_range<T> R>
        constexpr void append_range(R&& range) {
            if constexpr (detail::circular_vector::countable_range<R>) {
                const auto n = std::ranges::distance(range);
                auto first = std::ranges::begin(range);
                this->append_with(
                    static_cast<size_type>(n),
                    this->make_from(first)
                );
            } else {
                this->make_room_for(range);
                this->append_uncounted(
                    std::ranges::begin(range),
                    std::ranges::end(range)
                );
            }
        }

        // Only a non-empty vector has a last element to remove.
        constexpr void pop_back() noexcept {
            alloc_traits::destroy(this->alloc, this->address(this->sz - 1));
            --this->sz;
        }

        // Adds an element at the front, in amortized constant time.
        template<typename... Args>
        constexpr auto emplace_front(Args&&... args) -> reference {
            this->prepend_with(1, [&](value_type* const p) {
                this->construct(p, std::forward<Args>(args)...);
            });
            return this->front();
        }

        constexpr void push_front(const value_type& value) {
            this->emplace_front(value);
        }

        constexpr void push_front(value_type&& value) {
            this->emplace_front(std::move(value));
        }

        // Adds the elements of `range` at the front, in the same order. If
        // making one throws, the vector's elements are unchanged.
        template<detail::circular_vector::container_compatible_range<T> R>
        constexpr void prepend_range(R&& range) {
            if constexpr (detail::circular_vector::countable_range<R>) {
                const auto n = std::ranges::distance(range);
                auto first = std::ranges::begin(range);
                this->prepend_with(
                    static_cast<size_type>(n),
                    this->make_from(first)
                );
            } else {
                const size_type old_sz = this->sz;
                this->append_range(std::forward<R>(range));
                this->rotate_right(this->sz - old_sz);
            }
        }

        // Only a non-empty vector has a first element to remove.
        constexpr void pop_front() noexcept {
            alloc_traits::destroy(this->alloc, this->address(0));
            this->start = this->slot(1);
            --this->sz;
        }

        // Adds `value` at the end without ever growing: if the vector is
        // full, overwrites the first element, the oldest, and makes it the
        // last. After `reserve(n)` on a new vector, this keeps the latest `n`
        // values pushed. Takes constant time. The capacity must not be 0.
        constexpr auto push_back_overwrite(
            const value_type& value
        ) -> reference {
            if (this->sz < this->cap) {
                return this->emplace_back(value);
            }
            this->front() = value;
            this->rotate_left();
            return this->back();
        }

        constexpr auto push_back_overwrite(value_type&& value) -> reference {
            if (this->sz < this->cap) {
                return this->emplace_back(std::move(value));
            }
            this->front() = std::move(value);
            this->rotate_left();
            return this->back();
        }

        // Adds `value` at the front without ever growing: if the vector is
        // full, overwrites the last element, and makes it the first. Takes
        // constant time. The capacity must not be 0.
        constexpr auto push_front_overwrite(
            const value_type& value
        ) -> reference {
            if (this->sz < this->cap) {
                return this->emplace_front(value);
            }
            this->back() = value;
            this->rotate_right();
            return this->front();
        }

        constexpr auto push_front_overwrite(value_type&& value) -> reference {
            if (this->sz < this->cap) {
                return this->emplace_front(std::move(value));
            }
            this->back() = std::move(value);
            this->rotate_right();
            return this->front();
        }

        constexpr auto erase(const const_iterator position) -> iterator {
            return this->erase(position, position + 1);
        }

        constexpr auto erase(
            const const_iterator first,
            const const_iterator last
        ) -> iterator {
            const auto pos = static_cast<size_type>(first - this->cbegin());
            const auto count = static_cast<size_type>(last - first);
            if (count != 0) {
                std::move(
                    this->iterator_at(pos + count),
                    this->end(),
                    this->iterator_at(pos)
                );
                this->truncate(this->sz - count);
            }
            return this->iterator_at(pos);
        }

        // Grows with value-initialized elements, or shrinks from the end. If
        // growing throws, the vector is unchanged.
        constexpr void resize(const size_type n) {
            this->resize_with(n, [&](value_type* const p) {
                this->construct(p);
            });
        }

        constexpr void resize(const size_type n, const value_type& value) {
            this->resize_with(n, [&](value_type* const p) {
                this->construct(p, value);
            });
        }

        // Makes element `k` the first, and moves the ones before it to the
        // end. Wraps, so rotating by `size()` changes nothing. Takes constant
        // time when the vector is full, and otherwise moves `k` or
        // `size() - k` elements, whichever is less. Never allocates.
        constexpr void rotate_left(size_type k = 1) noexcept(
            std::is_nothrow_move_constructible_v<value_type>
        ) {
            if (this->sz == 0) {
                return;
            }

            k %= this->sz;
            if (this->sz == this->cap) {
                this->start = this->slot(k);
            } else if (k <= this->sz - k) {
                for (; k != 0; --k) {
                    this->move_front_to_back();
                }
            } else {
                for (k = this->sz - k; k != 0; --k) {
                    this->move_back_to_front();
                }
            }
        }

        // Moves the first element to position `k`, and the last `k` to the
        // start. Takes as long as `rotate_left()`.
        constexpr void rotate_right(const size_type k = 1) noexcept(
            std::is_nothrow_move_constructible_v<value_type>
        ) {
            if (this->sz != 0) {
                this->rotate_left(this->sz - k % this->sz);
            }
        }

        // Moves the elements, if they wrap around the end of the buffer, so
        // that they don't, in linear time and without allocating, and returns
        // them as one contiguous span. Changing the vector's size or rotating
        // it can make them wrap again.
        constexpr auto make_contiguous() -> std::span<value_type> {
            if (this->start > this->cap - this->sz) {
                // Elements `head` on are at the start of the buffer. Unless
                // it's full, move the ones before them, at its end, to just
                // after them. Either way, that leaves every element in the
                // first `sz` slots, but starting from the wrong one.
                const size_type head = this->cap - this->start;
                size_type first = this->start;
                if (this->sz != this->cap) {
                    for (size_type i = 0; i != head; ++i) {
                        this->move_front_to_back();
                    }
                    first = this->sz - head;
                }

                value_type* const p = this->raw();
                std::rotate(p, p + first, p + this->sz);
                this->start = 0;
            }
            return std::span<value_type>(this->address(0), this->sz);
        }

        // Swaps the buffers, so each iterator still refers to the same
        // element, now in the other vector.
        constexpr void swap(circular_vector& other) noexcept(
            alloc_traits::propagate_on_container_swap::value ||
            alloc_traits::is_always_equal::value
        ) {
            using std::swap;
            if constexpr (alloc_traits::propagate_on_container_swap::value) {
                swap(this->alloc, other.alloc);
            }
            swap(this->buffer, other.buffer);
            swap(this->start, other.start);
            swap(this->sz, other.sz);
            swap(this->cap, other.cap);
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    template<
        std::input_iterator InputIt,
        detail::circular_vector::allocator_like Alloc =
            std::allocator<std::iter_value_t<InputIt>>
    >
    circular_vector(InputIt, InputIt, Alloc = Alloc())
        -> circular_vector<std::iter_value_t<InputIt>, Alloc>;

    template<
        std::ranges::input_range R,
        detail::circular_vector::allocator_like Alloc =
            std::allocator<std::ranges::range_value_t<R>>
    >
    circular_vector(std::from_range_t, R&&, Alloc = Alloc())
        -> circular_vector<std::ranges::range_value_t<R>, Alloc>;

    // ── Operators ───────────────────────────────────────────────────────────
    // Compares elements in order from each vector's first element, wherever
    // the two vectors start in their buffers.
    template<typename T, typename Allocator>
    requires std::equality_comparable<T>
    [[nodiscard]]
    constexpr auto operator==(
        const circular_vector<T, Allocator>& lhs,
        const circular_vector<T, Allocator>& rhs
    ) -> bool {
        return std::equal(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
    }

    // Compares element by element, from each vector's first element.
    // Elements are ordered with `<=>` when they have it, and otherwise with
    // `<`.
    template<typename T, typename Allocator>
    requires requires(const T& value) {
        { value < value } -> std::convertible_to<bool>;
    }
    [[nodiscard]]
    constexpr auto operator<=>(
        const circular_vector<T, Allocator>& lhs,
        const circular_vector<T, Allocator>& rhs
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
    template<typename T, typename Allocator>
    constexpr void swap(
        circular_vector<T, Allocator>& lhs,
        circular_vector<T, Allocator>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }

    // Removes every element equal to `value`, and returns how many.
    template<typename T, typename Allocator, typename U = T>
    constexpr auto erase(
        circular_vector<T, Allocator>& vec,
        const U& value
    ) -> typename circular_vector<T, Allocator>::size_type {
        using size_type = circular_vector<T, Allocator>::size_type;
        const auto it = std::remove(vec.begin(), vec.end(), value);
        const auto removed = static_cast<size_type>(vec.end() - it);
        vec.erase(it, vec.end());
        return removed;
    }

    // Removes every element for which `pred` is true, and returns how many.
    template<typename T, typename Allocator, typename Predicate>
    constexpr auto erase_if(
        circular_vector<T, Allocator>& vec,
        Predicate pred
    ) -> typename circular_vector<T, Allocator>::size_type {
        using size_type = circular_vector<T, Allocator>::size_type;
        const auto it = std::remove_if(vec.begin(), vec.end(), pred);
        const auto removed = static_cast<size_type>(vec.end() - it);
        vec.erase(it, vec.end());
        return removed;
    }
} // namespace containers

namespace containers::pmr {
    // ── Type Aliases ────────────────────────────────────────────────────────
    template<typename T>
    using circular_vector =
        containers::circular_vector<T, std::pmr::polymorphic_allocator<T>>;
} // namespace containers::pmr

#endif // #ifndef CONTAINERS_CIRCULAR_VECTOR_HPP
