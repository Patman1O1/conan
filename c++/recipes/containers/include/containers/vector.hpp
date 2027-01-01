#ifndef CONTAINERS_VECTOR_HPP
#define CONTAINERS_VECTOR_HPP

// ISO C Includes
#include <cstddef>
#include <cstring>

// ISO C++ Includes
#include <algorithm>
#include <concepts>
#include <expected>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <utility>

// Local Includes
#include "containers/detail/vector/concepts.hpp"
#include "containers/detail/synth_three_way_fn.hpp"
#include "containers/is_trivially_relocatable.hpp"

namespace containers {
    // ── `enum class vector_error` Definition ────────────────────────────────
    // Why a `try_` function of `vector` failed.
    enum class vector_error {
        // A `std::length_error`: more elements than `max_size()` allows.
        too_long,

        // A `std::bad_alloc`: the allocator couldn't provide the memory.
        out_of_memory,

        // Anything else, thrown by an element, an iterator or a predicate.
        element_threw
    };
} // namespace containers

namespace containers::detail::vector {
    // ── Functions ───────────────────────────────────────────────────────────
    // Calls `f` and returns its result, or the error that matches what it
    // threw.
    template<typename F>
    [[nodiscard]]
    constexpr auto attempt(
        F&& f
    ) noexcept -> std::expected<std::invoke_result_t<F>, vector_error> {
        try {
            if constexpr (std::is_void_v<std::invoke_result_t<F>>) {
                std::forward<F>(f)();
                return {};
            } else {
                return std::forward<F>(f)();
            }
        } catch (const std::length_error&) {
            return std::unexpected(vector_error::too_long);
        } catch (const std::bad_alloc&) {
            return std::unexpected(vector_error::out_of_memory);
        } catch (...) {
            return std::unexpected(vector_error::element_threw);
        }
    }
} // namespace containers::detail::vector

namespace containers {
    // ── `class vector` Definition ───────────────────────────────────────────
    // A growable array, interchangeable with `std::vector<T, Allocator>`
    // (without `std::vector<bool>`'s packed-bits specialization).
    //
    // Whenever growing needs a new buffer, the new elements are built there
    // first, while the old ones are still in place, so arguments that refer
    // into the vector (`v.push_back(v[0])`) stay valid. The old elements are
    // then moved across if their move constructor can't throw, and copied
    // otherwise, so a failure leaves the vector as it was.
    //
    // With `std::allocator`, elements for which `is_trivially_relocatable_v`
    // is true are instead moved as raw bytes, when growing and when inserting
    // or erasing in the middle. Their move constructors, move assignments and
    // the destructors of the moved-from elements are then not called.
    //
    // Every function that can throw has a `noexcept` version whose name starts
    // with `try_`, which returns the reason for the failure instead (`try_at`
    // returns an empty optional). A failure leaves the vector as the throwing
    // version would, so a failed assign, insert or erase may have changed
    // some elements.
    template<typename T, typename Allocator = std::allocator<T>>
    class vector {
        static_assert(
            std::is_same_v<typename Allocator::value_type, T>,
            "containers::vector: Allocator::value_type must be T"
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

        using iterator = value_type*;

        using const_iterator = const value_type*;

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

        // ── `union relocated_value` Definition ──────────────────────────────
        // Room for a value that is moved out as raw bytes, so it must not be
        // destroyed here.
        union relocated_value {
            // ── Fields ──────────────────────────────────────────────────────
            value_type value;

            // ── Constructors ────────────────────────────────────────────────
            relocated_value() noexcept {}

            // ── Destructor ──────────────────────────────────────────────────
            ~relocated_value() {}
        };

        // ── Fields ──────────────────────────────────────────────────────────
        [[no_unique_address]]
        allocator_type alloc_;

        // Null when `cap_` is 0.
        pointer ptr_;

        size_type sz_;

        size_type cap_;

        // ── Static Methods (Private) ────────────────────────────────────────
        // Whether elements are moved to a new address as raw bytes. Another
        // allocator may want to see every construction and destruction, so
        // only `std::allocator` qualifies. A function, not a constant, so
        // that `T` may still be incomplete when the class is instantiated.
        [[nodiscard]]
        static consteval auto relocates_bytes() noexcept -> bool {
            return std::same_as<allocator_type, std::allocator<value_type>> &&
                is_trivially_relocatable_v<value_type>;
        }

        // Whether each element can be moved to a new address and destroyed
        // right away, because nothing can fail halfway.
        [[nodiscard]]
        static consteval auto relocates_one_by_one() noexcept -> bool {
            return std::same_as<allocator_type, std::allocator<value_type>> &&
                std::is_nothrow_move_constructible_v<value_type>;
        }

        // Whether copying the elements `It` points to is the same as copying
        // their bytes: they are `T`s side by side in memory, and copying one
        // runs no code. This leaves out `volatile` elements.
        template<typename It>
        [[nodiscard]]
        static consteval auto copies_bytes() noexcept -> bool {
            if constexpr (std::contiguous_iterator<It>) {
                using source = std::iter_reference_t<It>;
                return std::same_as<
                        allocator_type,
                        std::allocator<value_type>
                    > &&
                    std::same_as<
                        std::remove_const_t<std::remove_reference_t<source>>,
                        value_type
                    > &&
                    std::is_trivially_copyable_v<value_type> &&
                    std::is_trivially_constructible_v<value_type, source>;
            } else {
                return false;
            }
        }

        // Copies the bytes of `n` elements from `src` to `dest`, which may
        // overlap only if `Overlap` is true. Null pointers are fine when `n`
        // is 0. The casts tell the compiler that this is on purpose, for
        // types that aren't trivially copyable.
        template<bool Overlap>
        static void copy_bytes(
            const value_type* const src,
            const size_type n,
            value_type* const dest
        ) noexcept {
            if (n == 0) {
                return;
            }

            void* const to = static_cast<void*>(dest);
            const void* const from = static_cast<const void*>(src);
            if constexpr (Overlap) {
                std::memmove(to, from, n * sizeof(value_type));
            } else {
                std::memcpy(to, from, n * sizeof(value_type));
            }
        }

        // ── Methods (Private) ───────────────────────────────────────────────
        // The address of the first element, or null if there is no buffer.
        // `pointer` may be a class, so it's only used to hold, allocate and
        // free a buffer; elements are always reached through a
        // `value_type*`. A null `pointer` is checked for first, because such
        // a class may not allow `std::to_address` on it.
        [[nodiscard]]
        constexpr auto raw() const noexcept -> value_type* {
            if (this->ptr_ == nullptr) {
                return nullptr;
            }
            return std::to_address(this->ptr_);
        }

        [[nodiscard]]
        constexpr auto allocate(const size_type n) -> pointer {
            if (n > this->max_size()) {
                throw std::length_error("containers::vector");
            }
            return alloc_traits::allocate(this->alloc_, n);
        }

        constexpr void deallocate(
            pointer const ptr,
            const size_type n
        ) noexcept {
            if (ptr == nullptr) {
                return;
            }

            alloc_traits::deallocate(this->alloc_, ptr, n);
        }

        template<typename... Args>
        constexpr void construct(value_type* const p, Args&&... args) {
            alloc_traits::construct(
                this->alloc_,
                p,
                std::forward<Args>(args)...
            );
        }

        constexpr void destroy(
            value_type* first,
            value_type* const last
        ) noexcept {
            for (; first != last; ++first) {
                alloc_traits::destroy(this->alloc_, first);
            }
        }

        // Destroys every element and frees the buffer, leaving the vector
        // empty with no capacity.
        constexpr void release() noexcept {
            this->destroy(this->raw(), this->raw() + this->sz_);
            this->deallocate(this->ptr_, this->cap_);
            this->ptr_ = nullptr;
            this->sz_ = 0;
            this->cap_ = 0;
        }

        // Takes `other`'s buffer, which this vector's allocator must be able
        // to free. This vector must have no buffer of its own.
        constexpr void steal(vector& other) noexcept {
            this->ptr_ = std::exchange(other.ptr_, nullptr);
            this->sz_ = std::exchange(other.sz_, 0);
            this->cap_ = std::exchange(other.cap_, 0);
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

        // Constructs `n` elements from `where` on, as copies of the ones from
        // `first` on, which ends up after the last one copied. If a copy
        // throws, destroys the copies made so far and rethrows.
        template<typename It>
        constexpr void construct_from(
            value_type* const where,
            const size_type n,
            It& first
        ) {
            if constexpr (copies_bytes<It>()) {
                if !consteval {
                    copy_bytes<false>(std::to_address(first), n, where);
                    first += static_cast<std::iter_difference_t<It>>(n);
                    return;
                }
            }

            this->construct_n(where, n, [&](value_type* const p) -> void {
                this->construct(p, *first);
                ++first;
            });
        }

        // Inserts `count` elements, made by `make(where)`, before element
        // `pos`, when there is room for them and elements can be moved as raw
        // bytes. `make` must construct exactly `count` elements, and destroy
        // any it made if it throws, which leaves the vector unchanged. What it
        // reads must not be in the vector.
        template<typename Make>
        void insert_bytes(
            const size_type pos,
            const size_type count,
            Make&& make
        ) {
            value_type* const gap = this->raw() + pos;
            const size_type after = this->sz_ - pos;
            copy_bytes<true>(gap, after, gap + count);
            try {
                make(gap);
            } catch (...) {
                copy_bytes<true>(gap + count, after, gap);
                throw;
            }
            this->sz_ += count;
        }

        // Moves `[first, last)` into raw memory at `dest`, or copies them if
        // their move constructor could throw and they can be copied. If a
        // copy throws, destroys the copies made so far and rethrows, leaving
        // the source untouched.
        constexpr void relocate(
            value_type* first,
            value_type* const last,
            value_type* dest
        ) {
            value_type* const start = dest;
            try {
                for (; first != last; ++first, ++dest) {
                    this->construct(dest, std::move_if_noexcept(*first));
                }
            } catch (...) {
                this->destroy(start, dest);
                throw;
            }
        }

        // Moves `n` elements from `src` into raw memory at `dest`, leaving raw
        // memory behind. The two must not overlap. Keeping each move next to
        // its destruction, rather than in a second loop, lets the compiler
        // skip work on the moved-from element.
        constexpr void relocate_nothrow(
            value_type* const src,
            const size_type n,
            value_type* const dest
        ) noexcept {
            if constexpr (relocates_bytes()) {
                if !consteval {
                    copy_bytes<false>(src, n, dest);
                    return;
                }
            }

            for (size_type i = 0; i < n; ++i) {
                this->construct(dest + i, std::move_if_noexcept(src[i]));
                alloc_traits::destroy(this->alloc_, src + i);
            }
        }

        // The capacity to grow to so that `count` more elements fit: double
        // the current capacity, or just enough for them if that's more.
        // Takes the count, not the new size, which could overflow.
        [[nodiscard]]
        constexpr auto grown_capacity(
            const size_type count
        ) const -> size_type {
            const size_type max = this->max_size();
            if (count > max - this->sz_) {
                throw std::length_error("containers::vector");
            }
            if (this->cap_ >= max / 2) {
                return max;
            }
            return std::max(this->sz_ + count, 2 * this->cap_);
        }

        // Gives a vector with no buffer one of exactly `n` slots, and fills
        // it with elements made by `make(p)`. Never moves an element, so
        // they don't have to be movable.
        template<typename Make>
        constexpr void initialize_with(const size_type n, Make&& make) {
            if (n != 0) {
                this->ptr_ = this->allocate(n);
                this->cap_ = n;
                this->construct_n(this->raw(), n, make);
                this->sz_ = n;
            }
        }

        // Moves the elements into a new buffer of `new_cap` slots, with
        // `count` new elements, made by `make(where)`, between the first
        // `pos` elements and the rest. `make` must construct exactly `count`
        // elements, and destroy any it made if it throws.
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
            value_type* const old_first = this->raw();

            try {
                make(new_first + pos);
            } catch (...) {
                this->deallocate(new_buffer, new_cap);
                throw;
            }

            if (
                relocates_one_by_one() ||
                (relocates_bytes() && !std::is_constant_evaluated())
            ) {
                this->relocate_nothrow(old_first, pos, new_first);
                this->relocate_nothrow(
                    old_first + pos,
                    this->sz_ - pos,
                    new_first + pos + count
                );
                this->deallocate(this->ptr_, this->cap_);
                this->ptr_ = new_buffer;
                this->sz_ += count;
                this->cap_ = new_cap;
                return;
            }

            try {
                this->relocate(old_first, old_first + pos, new_first);
            } catch (...) {
                this->destroy(new_first + pos, new_first + pos + count);
                this->deallocate(new_buffer, new_cap);
                throw;
            }

            try {
                this->relocate(
                    old_first + pos,
                    old_first + this->sz_,
                    new_first + pos + count
                );
            } catch (...) {
                this->destroy(new_first, new_first + pos + count);
                this->deallocate(new_buffer, new_cap);
                throw;
            }

            this->destroy(old_first, old_first + this->sz_);
            this->deallocate(this->ptr_, this->cap_);
            this->ptr_ = new_buffer;
            this->sz_ += count;
            this->cap_ = new_cap;
        }

        // Fills a vector with no buffer from `[first, last)`. Never assigns
        // to an element, so they don't have to be assignable.
        template<typename It, typename Sent>
        constexpr void initialize_from(It first, const Sent last) {
            if constexpr (std::forward_iterator<It>) {
                const auto n = static_cast<size_type>(
                    std::ranges::distance(first, last)
                );
                if (n != 0) {
                    this->ptr_ = this->allocate(n);
                    this->cap_ = n;
                    this->construct_from(this->raw(), n, first);
                    this->sz_ = n;
                }
            } else {
                this->append_from(std::move(first), last);
            }
        }

        // Adds the elements of `[first, last)` at the end, without assigning
        // to any element. If anything throws, the elements are unchanged.
        template<typename It, typename Sent>
        constexpr void append_from(It first, const Sent last) {
            if constexpr (std::forward_iterator<It>) {
                const auto n = static_cast<size_type>(
                    std::ranges::distance(first, last)
                );
                this->append_with(n, [&](value_type* const where) -> void {
                    this->construct_from(where, n, first);
                });
            } else {
                // The length isn't known, so append one at a time. If one
                // throws, remove the appended ones.
                const size_type old_sz = this->sz_;
                try {
                    for (; first != last; ++first) {
                        this->emplace_back(*first);
                    }
                } catch (...) {
                    this->destroy(
                        this->raw() + old_sz,
                        this->raw() + this->sz_
                    );
                    this->sz_ = old_sz;
                    throw;
                }
            }
        }

        // Inserts the elements of `[first, last)` before element `pos`.
        template<typename It, typename Sent>
        constexpr void insert_from(
            const size_type pos,
            It first,
            const Sent last
        ) {
            if constexpr (std::forward_iterator<It>) {
                const auto n = static_cast<size_type>(
                    std::ranges::distance(first, last)
                );
                if (n == 0) {
                    return;
                }

                const auto make = [&](value_type* const where) -> void {
                    this->construct_from(where, n, first);
                };

                if (n > this->cap_ - this->sz_) {
                    this->reallocate_with(
                        this->grown_capacity(n),
                        pos,
                        n,
                        make
                    );
                    return;
                }

                if constexpr (relocates_bytes()) {
                    if !consteval {
                        this->insert_bytes(pos, n, make);
                        return;
                    }
                }

                // Append, then rotate into place.
                make(this->raw() + this->sz_);
                this->sz_ += n;
                std::rotate(
                    this->begin() + pos,
                    this->end() - n,
                    this->end()
                );
            } else {
                // The length isn't known, so append, then rotate into place.
                const size_type old_sz = this->sz_;
                this->append_from(std::move(first), last);
                std::rotate(
                    this->begin() + pos,
                    this->begin() + old_sz,
                    this->end()
                );
            }
        }

        // Replaces the elements with those of `[first, last)`.
        template<typename It, typename Sent>
        constexpr void assign_from(It first, const Sent last) {
            if constexpr (std::forward_iterator<It>) {
                const auto n = static_cast<size_type>(
                    std::ranges::distance(first, last)
                );

                if (n > this->cap_) {
                    // Build the new elements in a new buffer before letting
                    // go of the old ones.
                    const pointer new_buffer = this->allocate(n);
                    value_type* const new_first = std::to_address(new_buffer);
                    try {
                        this->construct_from(new_first, n, first);
                    } catch (...) {
                        this->deallocate(new_buffer, n);
                        throw;
                    }
                    this->release();
                    this->ptr_ = new_buffer;
                    this->sz_ = n;
                    this->cap_ = n;
                    return;
                }

                value_type* const p = this->raw();
                if constexpr (
                    copies_bytes<It>() &&
                    std::is_trivially_assignable_v<
                        reference,
                        std::iter_reference_t<It>
                    >
                ) {
                    if !consteval {
                        copy_bytes<true>(std::to_address(first), n, p);
                        this->sz_ = n;
                        return;
                    }
                }

                const size_type common = std::min(n, this->sz_);
                for (size_type i = 0; i < common; ++i, ++first) {
                    p[i] = *first;
                }

                if (n > this->sz_) {
                    this->construct_from(
                        p + this->sz_,
                        n - this->sz_,
                        first
                    );
                } else {
                    this->destroy(p + n, p + this->sz_);
                }
                this->sz_ = n;
            } else {
                value_type* const p = this->raw();
                size_type i = 0;
                for (; i < this->sz_ && first != last; ++i, ++first) {
                    p[i] = *first;
                }

                if (i < this->sz_) {
                    this->destroy(p + i, p + this->sz_);
                    this->sz_ = i;
                    return;
                }

                for (; first != last; ++first) {
                    this->emplace_back(*first);
                }
            }
        }

        // Adds `count` elements, made by `make(where)`, at the end. `make` must
        // construct exactly `count` elements, and destroy any it made if it
        // throws, which leaves the vector unchanged.
        template<typename Make>
        constexpr void append_with(const size_type count, Make&& make) {
            if (count > this->cap_ - this->sz_) {
                this->reallocate_with(
                    this->grown_capacity(count),
                    this->sz_,
                    count,
                    make
                );
                return;
            }

            make(this->raw() + this->sz_);
            this->sz_ += count;
        }

        // Resizes to `n` elements, making new ones with `make(p)`.
        template<typename Make>
        constexpr void resize_with(const size_type n, Make&& make) {
            if (n <= this->sz_) {
                this->destroy(this->raw() + n, this->raw() + this->sz_);
                this->sz_ = n;
                return;
            }

            const size_type count = n - this->sz_;
            this->append_with(count, [&](value_type* const where) -> void {
                this->construct_n(where, count, make);
            });
        }

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr vector() noexcept(noexcept(allocator_type()))
            requires std::default_initializable<allocator_type>
            : vector(allocator_type()) {}

        constexpr explicit vector(const allocator_type& alloc) noexcept
            : alloc_(alloc), ptr_(nullptr), sz_(0), cap_(0) {}

        // `n` value-initialized elements.
        constexpr explicit vector(
            const size_type n,
            const allocator_type& alloc = allocator_type()
        ) : vector(alloc) {
            this->initialize_with(n, [&](value_type* const p) -> void {
                this->construct(p);
            });
        }

        // `n` copies of `value`.
        constexpr vector(
            const size_type n,
            const_reference value,
            const allocator_type& alloc = allocator_type()
        ) : vector(alloc) {
            this->initialize_with(n, [&](value_type* const p) -> void {
                this->construct(p, value);
            });
        }

        template<std::input_iterator InputIt>
        constexpr vector(
            InputIt first,
            InputIt last,
            const allocator_type& alloc = allocator_type()
        ) : vector(alloc) {
            this->initialize_from(std::move(first), std::move(last));
        }

        template<detail::vector::container_compatible_range<T> R>
        constexpr vector(
            std::from_range_t,
            R&& range,
            const allocator_type& alloc = allocator_type()
        ) : vector(alloc) {
            if constexpr (
                std::ranges::sized_range<R> &&
                !std::ranges::forward_range<R>
            ) {
                this->reserve(
                    static_cast<size_type>(std::ranges::size(range))
                );
            }
            this->initialize_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        constexpr vector(
            const std::initializer_list<value_type> values,
            const allocator_type& alloc = allocator_type()
        ) : vector(alloc) {
            this->initialize_from(values.begin(), values.end());
        }

        constexpr vector(const vector& other)
            : vector(
                other,
                alloc_traits::select_on_container_copy_construction(
                    other.alloc_
                )
            ) {}

        constexpr vector(
            const vector& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : vector(alloc) {
            this->initialize_from(other.begin(), other.end());
        }

        constexpr vector(vector&& other) noexcept
            : alloc_(std::move(other.alloc_)),
              ptr_(std::exchange(other.ptr_, nullptr)),
              sz_(std::exchange(other.sz_, 0)),
              cap_(std::exchange(other.cap_, 0)) {}

        // Takes `other`'s buffer if `alloc` can free it, and otherwise moves
        // its elements one by one, leaving them moved-from in `other`.
        constexpr vector(
            vector&& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : vector(alloc) {
            if (
                alloc_traits::is_always_equal::value ||
                this->alloc_ == other.alloc_
            ) {
                this->steal(other);
            } else {
                this->initialize_from(
                    std::make_move_iterator(other.begin()),
                    std::make_move_iterator(other.end())
                );
            }
        }

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~vector() { this->release(); }

        // ── Static Methods ──────────────────────────────────────────────────
        // Makes a vector with the constructor that takes `args`, since a
        // constructor can't return an error itself.
        template<typename... Args>
        [[nodiscard]]
        static constexpr auto try_make(
            Args&&... args
        ) noexcept -> std::expected<vector, vector_error> {
            return detail::vector::attempt([&] {
                return vector(std::forward<Args>(args)...);
            });
        }

        [[nodiscard]]
        static constexpr auto try_make(
            const std::initializer_list<value_type> values,
            const allocator_type& alloc = allocator_type()
        ) noexcept -> std::expected<vector, vector_error> {
            return detail::vector::attempt([&] {
                return vector(values, alloc);
            });
        }

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(const vector& other) -> vector& {
            if (this == std::addressof(other)) {
                return *this;
            }

            if constexpr (
                alloc_traits::propagate_on_container_copy_assignment::value
            ) {
                // The old buffer must be freed by the allocator that made it.
                if (
                    !alloc_traits::is_always_equal::value &&
                    this->alloc_ != other.alloc_
                ) {
                    this->release();
                }
                this->alloc_ = other.alloc_;
            }

            this->assign_from(other.begin(), other.end());
            return *this;
        }

        constexpr auto operator=(vector&& other) noexcept(
            alloc_traits::propagate_on_container_move_assignment::value ||
            alloc_traits::is_always_equal::value
        ) -> vector& {
            if (this == std::addressof(other)) {
                return *this;
            }

            if constexpr (
                alloc_traits::propagate_on_container_move_assignment::value
            ) {
                this->release();
                this->alloc_ = std::move(other.alloc_);
                this->steal(other);
            } else if (
                alloc_traits::is_always_equal::value ||
                this->alloc_ == other.alloc_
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
        ) -> vector& {
            this->assign_from(values.begin(), values.end());
            return *this;
        }

        // Only an index less than `size()` may be used.
        [[nodiscard]]
        constexpr auto operator[](const size_type pos) noexcept -> reference {
            return this->raw()[pos];
        }

        [[nodiscard]]
        constexpr auto operator[](
            const size_type pos
        ) const noexcept -> const_reference {
            return this->raw()[pos];
        }

        // ── Methods ─────────────────────────────────────────────────────────
        constexpr void assign(const size_type n, const_reference value) {
            if (n > this->cap_) {
                // `value` may be an element, so copy it before letting go of
                // the old buffer.
                vector replacement(n, value, this->alloc_);
                this->release();
                this->steal(replacement);
                return;
            }

            value_type* const p = this->raw();
            std::fill_n(p, std::min(n, this->sz_), value);
            if (n > this->sz_) {
                this->construct_n(
                    p + this->sz_,
                    n - this->sz_,
                    [&](value_type* const q) -> void {
                        this->construct(q, value);
                    }
                );
            } else {
                this->destroy(p + n, p + this->sz_);
            }
            this->sz_ = n;
        }

        template<std::input_iterator InputIt>
        constexpr void assign(const InputIt first, const InputIt last) {
            this->assign_from(std::move(first), std::move(last));
        }

        constexpr void assign(const std::initializer_list<value_type> values) {
            this->assign_from(values.begin(), values.end());
        }

        [[nodiscard]]
        constexpr auto try_assign(
            const size_type n,
            const_reference value
        ) noexcept -> std::expected<void, vector_error> {
            return detail::vector::attempt([&] { this->assign(n, value); });
        }

        template<std::input_iterator InputIt>
        [[nodiscard]]
        constexpr auto try_assign(
            const InputIt first,
            const InputIt last
        ) noexcept -> std::expected<void, vector_error> {
            return detail::vector::attempt([&] { this->assign(first, last); });
        }

        [[nodiscard]]
        constexpr auto try_assign(
            const std::initializer_list<value_type> values
        ) noexcept -> std::expected<void, vector_error> {
            return detail::vector::attempt([&] { this->assign(values); });
        }

        // Like `*this = other`.
        [[nodiscard]]
        constexpr auto try_assign(
            const vector& other
        ) noexcept -> std::expected<void, vector_error> {
            return detail::vector::attempt([&] { *this = other; });
        }

        [[nodiscard]]
        constexpr auto try_assign(
            vector&& other
        ) noexcept -> std::expected<void, vector_error> {
            return detail::vector::attempt([&] { *this = std::move(other); });
        }

        template<detail::vector::container_compatible_range<T> R>
        constexpr void assign_range(R&& range) {
            this->assign_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        template<detail::vector::container_compatible_range<T> R>
        [[nodiscard]]
        constexpr auto try_assign_range(
            R&& range
        ) noexcept -> std::expected<void, vector_error> {
            return detail::vector::attempt([&] {
                this->assign_range(std::forward<R>(range));
            });
        }

        [[nodiscard]]
        constexpr auto get_allocator() const noexcept -> allocator_type {
            return this->alloc_;
        }

        [[nodiscard]]
        constexpr auto at(const size_type pos) -> reference {
            if (pos >= this->sz_) [[unlikely]] {
                throw std::out_of_range("containers::vector::at");
            }
            return this->raw()[pos];
        }

        [[nodiscard]]
        constexpr auto at(const size_type pos) const -> const_reference {
            if (pos >= this->sz_) [[unlikely]] {
                throw std::out_of_range("containers::vector::at");
            }
            return this->raw()[pos];
        }

        // Empty when `pos` is not less than `size()`.
        [[nodiscard]]
        constexpr auto try_at(
            const size_type pos
        ) noexcept -> std::optional<std::reference_wrapper<value_type>> {
            if (pos >= this->sz_) [[unlikely]] {
                return std::nullopt;
            }
            return this->raw()[pos];
        }

        [[nodiscard]]
        constexpr auto try_at(
            const size_type pos
        ) const noexcept -> std::optional<
            std::reference_wrapper<const value_type>
        > {
            if (pos >= this->sz_) [[unlikely]] {
                return std::nullopt;
            }
            return this->raw()[pos];
        }

        // Only a non-empty vector has a first element.
        [[nodiscard]]
        constexpr auto front() noexcept -> reference {
            return this->raw()[0];
        }

        [[nodiscard]]
        constexpr auto front() const noexcept -> const_reference {
            return this->raw()[0];
        }

        // Only a non-empty vector has a last element.
        [[nodiscard]]
        constexpr auto back() noexcept -> reference {
            return this->raw()[this->sz_ - 1];
        }

        [[nodiscard]]
        constexpr auto back() const noexcept -> const_reference {
            return this->raw()[this->sz_ - 1];
        }

        // Null when the vector has no capacity.
        [[nodiscard]]
        constexpr auto data() noexcept -> value_type* { return this->raw(); }

        [[nodiscard]]
        constexpr auto data() const noexcept -> const value_type* {
            return this->raw();
        }

        [[nodiscard]]
        constexpr auto begin() noexcept -> iterator { return this->raw(); }

        [[nodiscard]]
        constexpr auto begin() const noexcept -> const_iterator {
            return this->raw();
        }

        [[nodiscard]]
        constexpr auto cbegin() const noexcept -> const_iterator {
            return this->raw();
        }

        [[nodiscard]]
        constexpr auto end() noexcept -> iterator {
            return this->raw() + this->sz_;
        }

        [[nodiscard]]
        constexpr auto end() const noexcept -> const_iterator {
            return this->raw() + this->sz_;
        }

        [[nodiscard]]
        constexpr auto cend() const noexcept -> const_iterator {
            return this->raw() + this->sz_;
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
            return const_reverse_iterator(this->end());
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
            return const_reverse_iterator(this->begin());
        }

        [[nodiscard]]
        constexpr auto empty() const noexcept -> bool {
            return this->sz_ == 0;
        }

        [[nodiscard]]
        constexpr auto size() const noexcept -> size_type { return this->sz_; }

        // The most elements the allocator could provide, and that pointer
        // differences can still count.
        [[nodiscard]]
        constexpr auto max_size() const noexcept -> size_type {
            return std::min<size_type>(
                alloc_traits::max_size(this->alloc_),
                static_cast<size_type>(
                    std::numeric_limits<difference_type>::max()
                ) / sizeof(value_type)
            );
        }

        // Makes room for at least `n` elements. If moving the elements
        // across throws, the vector is unchanged.
        constexpr void reserve(const size_type n) {
            if (n > this->max_size()) {
                throw std::length_error("containers::vector::reserve");
            }
            if (n <= this->cap_) {
                return;
            }
            this->reallocate_with(n, this->sz_, 0, [](value_type*) -> void {});
        }

        [[nodiscard]]
        constexpr auto try_reserve(
            const size_type n
        ) noexcept -> std::expected<void, vector_error> {
            return detail::vector::attempt([&] { this->reserve(n); });
        }

        [[nodiscard]]
        constexpr auto capacity() const noexcept -> size_type {
            return this->cap_;
        }

        // Frees unused capacity, moving the elements into a buffer that fits
        // them exactly.
        constexpr void shrink_to_fit() {
            if (this->cap_ == this->sz_) {
                return;
            }
            if (this->sz_ == 0) {
                this->release();
                return;
            }
            this->reallocate_with(
                this->sz_,
                this->sz_,
                0,
                [](value_type*) -> void {}
            );
        }

        [[nodiscard]]
        constexpr auto try_shrink_to_fit(
        ) noexcept -> std::expected<void, vector_error> {
            return detail::vector::attempt([&] { this->shrink_to_fit(); });
        }

        constexpr void clear() noexcept {
            this->destroy(this->raw(), this->raw() + this->sz_);
            this->sz_ = 0;
        }

        constexpr auto insert(
            const const_iterator position,
            const_reference value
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
            const_reference value
        ) -> iterator {
            const auto pos = static_cast<size_type>(position - this->cbegin());
            if (n == 0) {
                return this->begin() + pos;
            }

            if (n > this->cap_ - this->sz_) {
                this->reallocate_with(
                    this->grown_capacity(n),
                    pos,
                    n,
                    [&](value_type* const where) -> void {
                        this->construct_n(
                            where,
                            n,
                            [&](value_type* const p
                        ) -> void { this->construct(p, value); });
                    }
                );
                return this->begin() + pos;
            }

            // `value` may be an element that making room would move, so copy
            // it first.
            const temporary_value copy(this->alloc_, value);

            if constexpr (relocates_bytes()) {
                if !consteval {
                    this->insert_bytes(pos, n, [&](value_type* const where) {
                        this->construct_n(where, n, [&](value_type* const p) {
                            this->construct(p, copy.value);
                        });
                    });
                    return this->begin() + pos;
                }
            }

            // Append the copies, then rotate them into place.
            this->construct_n(
                this->raw() + this->sz_,
                n,
                [&](value_type* const p) -> void {
                    this->construct(p, copy.value);
                }
            );
            this->sz_ += n;
            std::rotate(this->begin() + pos, this->end() - n, this->end());
            return this->begin() + pos;
        }

        template<std::input_iterator InputIt>
        constexpr auto insert(
            const const_iterator position,
            const InputIt first,
            const InputIt last
        ) -> iterator {
            const auto pos = static_cast<size_type>(position - this->cbegin());
            this->insert_from(pos, std::move(first), std::move(last));
            return this->begin() + pos;
        }

        constexpr auto insert(
            const const_iterator position,
            const std::initializer_list<value_type> values
        ) -> iterator {
            return this->insert(position, values.begin(), values.end());
        }

        [[nodiscard]]
        constexpr auto try_insert(
            const const_iterator position,
            const_reference value
        ) noexcept -> std::expected<iterator, vector_error> {
            return detail::vector::attempt([&] {
                return this->insert(position, value);
            });
        }

        [[nodiscard]]
        constexpr auto try_insert(
            const const_iterator position,
            value_type&& value
        ) noexcept -> std::expected<iterator, vector_error> {
            return detail::vector::attempt([&] {
                return this->insert(position, std::move(value));
            });
        }

        [[nodiscard]]
        constexpr auto try_insert(
            const const_iterator position,
            const size_type n,
            const_reference value
        ) noexcept -> std::expected<iterator, vector_error> {
            return detail::vector::attempt([&] {
                return this->insert(position, n, value);
            });
        }

        template<std::input_iterator InputIt>
        [[nodiscard]]
        constexpr auto try_insert(
            const const_iterator position,
            const InputIt first,
            const InputIt last
        ) noexcept -> std::expected<iterator, vector_error> {
            return detail::vector::attempt([&] {
                return this->insert(position, first, last);
            });
        }

        [[nodiscard]]
        constexpr auto try_insert(
            const const_iterator position,
            const std::initializer_list<value_type> values
        ) noexcept -> std::expected<iterator, vector_error> {
            return detail::vector::attempt([&] {
                return this->insert(position, values);
            });
        }

        template<detail::vector::container_compatible_range<T> R>
        constexpr auto insert_range(
            const const_iterator position,
            R&& range
        ) -> iterator {
            const auto pos = static_cast<size_type>(position - this->cbegin());
            this->insert_from(
                pos,
                std::ranges::begin(range),
                std::ranges::end(range)
            );
            return this->begin() + pos;
        }

        template<detail::vector::container_compatible_range<T> R>
        [[nodiscard]]
        constexpr auto try_insert_range(
            const const_iterator position,
            R&& range
        ) noexcept -> std::expected<iterator, vector_error> {
            return detail::vector::attempt([&] {
                return this->insert_range(position, std::forward<R>(range));
            });
        }

        template<typename... Args>
        constexpr auto emplace(
            const const_iterator position,
            Args&&... args
        ) -> iterator {
            const auto pos = static_cast<size_type>(position - this->cbegin());

            if (this->sz_ == this->cap_) {
                this->reallocate_with(
                    this->grown_capacity(1),
                    pos,
                    1,
                    [&](value_type* const where) {
                        this->construct(where, std::forward<Args>(args)...);
                    }
                );
            } else if (pos == this->sz_) {
                this->construct(
                    this->raw() + pos,
                    std::forward<Args>(args)...
                );
                ++this->sz_;
            } else {
                // The arguments may refer to elements that shifting would
                // move, so make the new value first.
                if constexpr (relocates_bytes()) {
                    if !consteval {
                        union relocated_value made;
                        value_type* const value = std::addressof(made.value);
                        this->construct(value, std::forward<Args>(args)...);
                        this->insert_bytes(
                            pos,
                            1,
                            [&](value_type* const where) -> void {
                                copy_bytes<false>(value, 1, where);
                            }
                        );
                        return this->begin() + pos;
                    }
                }

                temporary_value made(
                    this->alloc_,
                    std::forward<Args>(args)...
                );
                value_type* const p = this->raw();
                this->construct(p + this->sz_, std::move(p[this->sz_ - 1]));
                ++this->sz_;
                std::move_backward(
                    p + pos,
                    p + this->sz_ - 2,
                    p + this->sz_ - 1
                );
                p[pos] = std::move(made.value);
            }
            return this->begin() + pos;
        }

        template<typename... Args>
        [[nodiscard]]
        constexpr auto try_emplace(
            const const_iterator position,
            Args&&... args
        ) noexcept -> std::expected<iterator, vector_error> {
            return detail::vector::attempt([&] {
                return this->emplace(position, std::forward<Args>(args)...);
            });
        }

        template<typename... Args>
        constexpr auto emplace_back(Args&&... args) -> reference {
            if (this->sz_ == this->cap_) {
                this->reallocate_with(
                    this->grown_capacity(1),
                    this->sz_,
                    1,
                    [&](value_type* const where) {
                        this->construct(where, std::forward<Args>(args)...);
                    }
                );
            } else {
                this->construct(
                    this->raw() + this->sz_,
                    std::forward<Args>(args)...
                );
                ++this->sz_;
            }
            return this->back();
        }

        // Returns an iterator to the new element, because `std::expected`
        // can't hold a reference.
        template<typename... Args>
        [[nodiscard]]
        constexpr auto try_emplace_back(
            Args&&... args
        ) noexcept -> std::expected<iterator, vector_error> {
            return detail::vector::attempt([&] {
                this->emplace_back(std::forward<Args>(args)...);
                return this->end() - 1;
            });
        }

        constexpr void push_back(const_reference value) {
            this->emplace_back(value);
        }

        constexpr void push_back(value_type&& value) {
            this->emplace_back(std::move(value));
        }

        [[nodiscard]]
        constexpr auto try_push_back(
            const_reference value
        ) noexcept -> std::expected<void, vector_error> {
            return detail::vector::attempt([&] { this->push_back(value); });
        }

        [[nodiscard]]
        constexpr auto try_push_back(
            value_type&& value
        ) noexcept -> std::expected<void, vector_error> {
            return detail::vector::attempt([&] {
                this->push_back(std::move(value));
            });
        }

        template<detail::vector::container_compatible_range<T> R>
        constexpr void append_range(R&& range) {
            this->append_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        template<detail::vector::container_compatible_range<T> R>
        [[nodiscard]]
        constexpr auto try_append_range(
            R&& range
        ) noexcept -> std::expected<void, vector_error> {
            return detail::vector::attempt([&] {
                this->append_range(std::forward<R>(range));
            });
        }

        // Only a non-empty vector has a last element to remove.
        constexpr void pop_back() noexcept {
            --this->sz_;
            alloc_traits::destroy(this->alloc_, this->raw() + this->sz_);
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
                value_type* const p = this->raw();
                if constexpr (relocates_bytes()) {
                    if !consteval {
                        this->destroy(p + pos, p + pos + count);
                        copy_bytes<true>(
                            p + pos + count,
                            this->sz_ - pos - count,
                            p + pos
                        );
                        this->sz_ -= count;
                        return this->begin() + pos;
                    }
                }

                std::move(p + pos + count, p + this->sz_, p + pos);
                this->destroy(p + this->sz_ - count, p + this->sz_);
                this->sz_ -= count;
            }
            return this->begin() + pos;
        }

        [[nodiscard]]
        constexpr auto try_erase(
            const const_iterator position
        ) noexcept -> std::expected<iterator, vector_error> {
            return detail::vector::attempt([&] {
                return this->erase(position);
            });
        }

        [[nodiscard]]
        constexpr auto try_erase(
            const const_iterator first,
            const const_iterator last
        ) noexcept -> std::expected<iterator, vector_error> {
            return detail::vector::attempt([&] {
                return this->erase(first, last);
            });
        }

        // Grows with value-initialized elements, or shrinks from the end. If
        // growing throws, the vector is unchanged.
        constexpr void resize(const size_type n) {
            this->resize_with(n, [&](value_type* const p) -> void {
                this->construct(p);
            });
        }

        constexpr void resize(const size_type n, const_reference value) {
            this->resize_with(n, [&](value_type* const p) -> void {
                this->construct(p, value);
            });
        }

        [[nodiscard]]
        constexpr auto try_resize(
            const size_type n
        ) noexcept -> std::expected<void, vector_error> {
            return detail::vector::attempt([&] { this->resize(n); });
        }

        [[nodiscard]]
        constexpr auto try_resize(
            const size_type n,
            const_reference value
        ) noexcept -> std::expected<void, vector_error> {
            return detail::vector::attempt([&] { this->resize(n, value); });
        }

        constexpr void swap(vector& other) noexcept(
            alloc_traits::propagate_on_container_swap::value ||
            alloc_traits::is_always_equal::value
        ) {
            using std::swap;
            if constexpr (alloc_traits::propagate_on_container_swap::value) {
                swap(this->alloc_, other.alloc_);
            }
            swap(this->ptr_, other.ptr_);
            swap(this->sz_, other.sz_);
            swap(this->cap_, other.cap_);
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    template<
        std::input_iterator InputIt,
        detail::vector::allocator_like Alloc =
            std::allocator<std::iter_value_t<InputIt>>
    >
    vector(InputIt, InputIt, Alloc = Alloc())
        -> vector<std::iter_value_t<InputIt>, Alloc>;

    template<
        std::ranges::input_range R,
        detail::vector::allocator_like Alloc =
            std::allocator<std::ranges::range_value_t<R>>
    >
    vector(std::from_range_t, R&&, Alloc = Alloc())
        -> vector<std::ranges::range_value_t<R>, Alloc>;

    // ── Operators ───────────────────────────────────────────────────────────
    template<typename T, typename Allocator>
    requires std::equality_comparable<T>
    [[nodiscard]]
    constexpr auto operator==(
        const vector<T, Allocator>& lhs,
        const vector<T, Allocator>& rhs
    ) -> bool {
        return std::equal(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
    }

    // Compares element by element. Elements are ordered with `<=>` when they
    // have it, and otherwise with `<`.
    template<typename T, typename Allocator>
    requires requires(const T& value) {
        { value < value } -> std::convertible_to<bool>;
    }
    [[nodiscard]]
    constexpr auto operator<=>(
        const vector<T, Allocator>& lhs,
        const vector<T, Allocator>& rhs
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
        vector<T, Allocator>& lhs,
        vector<T, Allocator>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }

    // Removes every element equal to `value`, and returns how many.
    template<typename T, typename Allocator, typename U = T>
    constexpr auto erase(
        vector<T, Allocator>& vec,
        const U& value
    ) -> vector<T, Allocator>::size_type {
        using size_type = vector<T, Allocator>::size_type;
        const auto it = std::remove(vec.begin(), vec.end(), value);
        const auto removed = static_cast<size_type>(vec.end() - it);
        vec.erase(it, vec.end());
        return removed;
    }

    // Removes every element for which `pred` is true, and returns how many.
    template<typename T, typename Allocator, typename Predicate>
    constexpr auto erase_if(
        vector<T, Allocator>& vec,
        Predicate pred
    ) -> vector<T, Allocator>::size_type {
        using size_type = vector<T, Allocator>::size_type;
        const auto it = std::remove_if(vec.begin(), vec.end(), pred);
        const auto removed = static_cast<size_type>(vec.end() - it);
        vec.erase(it, vec.end());
        return removed;
    }

    template<typename T, typename Allocator, typename U = T>
    [[nodiscard]]
    constexpr auto try_erase(
        vector<T, Allocator>& vec,
        const U& value
    ) noexcept -> std::expected<
        typename vector<T, Allocator>::size_type,
        vector_error
    > {
        return detail::vector::attempt([&] {
            return containers::erase(vec, value);
        });
    }

    template<typename T, typename Allocator, typename Predicate>
    [[nodiscard]]
    constexpr auto try_erase_if(
        vector<T, Allocator>& vec,
        Predicate pred
    ) noexcept -> std::expected<
        typename vector<T, Allocator>::size_type,
        vector_error
    > {
        return detail::vector::attempt([&] {
            return containers::erase_if(vec, std::move(pred));
        });
    }
} // namespace containers

#endif // CONTAINERS_VECTOR_HPP
