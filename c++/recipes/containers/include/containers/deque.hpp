#ifndef CONTAINERS_DEQUE_HPP
#define CONTAINERS_DEQUE_HPP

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
#include <stdexcept>
#include <type_traits>
#include <utility>

// Local Includes
#include "containers/detail/deque/block_size.hpp"
#include "containers/detail/deque/concepts.hpp"
#include "containers/detail/deque/iterator.hpp"
#include "containers/detail/synth_three_way_fn.hpp"

namespace containers {
    // ── `class deque` Definition ────────────────────────────────────────────
    // A double-ended queue, interchangeable with C++26's
    // `std::deque<T, Allocator>`.
    //
    // The elements live in blocks of a fixed size, and a map holds a pointer
    // to each block in order. Growing at either end adds blocks and never
    // moves an element, so references stay valid, arguments that refer into
    // the deque (`d.push_back(d[0])`) are safe, and a failure leaves the
    // deque as it was.
    //
    // When the map runs out of room at one end, its pointers are moved back
    // to the middle, or to a larger map if it's more than half full.
    //
    // Up to one unused block is kept past each end, so that adding and
    // removing elements around the edge of a block doesn't allocate each
    // time. Growing at one end takes the unused block from the other end
    // before allocating, so a queue of a steady size reuses its blocks.
    //
    // An empty deque that has never had an element has allocated nothing.
    template<typename T, typename Allocator = std::allocator<T>>
    class deque {
        static_assert(
            std::is_same_v<typename Allocator::value_type, T>,
            "containers::deque: Allocator::value_type must be T"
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

        using iterator = detail::deque::iterator<value_type, pointer, false>;

        using const_iterator =
            detail::deque::iterator<value_type, pointer, true>;

        using reverse_iterator = std::reverse_iterator<iterator>;

        using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using alloc_traits = std::allocator_traits<allocator_type>;

        using map_allocator =
            alloc_traits::template rebind_alloc<pointer>;

        using map_traits = std::allocator_traits<map_allocator>;

        using map_pointer = map_traits::pointer;

        // ── Constants (Private) ─────────────────────────────────────────────
        // The number of elements in a block.
        static constexpr size_type block_size =
            detail::deque::block_size<value_type>;

        // The fewest slots a growing map is given.
        static constexpr size_type min_map_size = 8;

        // ── Fields ──────────────────────────────────────────────────────────
        // Positions count from the start of the map's first block, so
        // position `pos` is in block `pos / block_size`. The elements are at
        // positions `start` to `start + sz`, and every block that holds one
        // is allocated. So is the block `start` is in the middle of, even
        // when there are no elements.
        [[no_unique_address]]
        allocator_type alloc;

        // Null when `map_size` is 0. Slots without a block are null. One more
        // slot follows the `map_size` ones and is always null, so that an
        // iterator can look up the block at `end()` even when it's past them.
        map_pointer map;

        size_type map_size;

        size_type start;

        size_type sz;

        // ── Methods (Private) ───────────────────────────────────────────────
        // The number of blocks needed for `n` elements that start a block.
        [[nodiscard]]
        static constexpr auto blocks_for(
            const size_type n
        ) noexcept -> size_type {
            return n / block_size + (n % block_size != 0 ? 1 : 0);
        }

        [[nodiscard]]
        constexpr auto slots() const noexcept -> pointer* {
            if (this->map == nullptr) {
                return nullptr;
            }
            return std::to_address(this->map);
        }

        // The slot of the first block in use.
        [[nodiscard]]
        constexpr auto first_block() const noexcept -> size_type {
            return this->start / block_size;
        }

        // The slot after the last block in use.
        [[nodiscard]]
        constexpr auto end_block() const noexcept -> size_type {
            return blocks_for(this->start + this->sz);
        }

        // Where the element at position `pos` is, or would be.
        [[nodiscard]]
        constexpr auto address(
            const size_type pos
        ) const noexcept -> value_type* {
            return std::to_address(this->slots()[pos / block_size]) +
                pos % block_size;
        }

        // An iterator to the element at index `i`.
        [[nodiscard]]
        constexpr auto iterator_at(const size_type i) noexcept -> iterator {
            return iterator(this->slots(), this->start + i);
        }

        template<typename... Args>
        constexpr void construct(value_type* const p, Args&&... args) {
            alloc_traits::construct(
                this->alloc,
                p,
                std::forward<Args>(args)...
            );
        }

        // The number of slots from position `pos` to the end of its block.
        [[nodiscard]]
        static constexpr auto left_in_block(
            const size_type pos
        ) noexcept -> size_type {
            return block_size - pos % block_size;
        }

        // Calls `f(first, last)` for each run of adjacent slots that
        // positions `first` to `last` are made of, in order.
        template<typename F>
        constexpr void for_each_run(
            size_type first,
            const size_type last,
            F&& f
        ) const {
            while (first != last) {
                const size_type n =
                    std::min(last - first, left_in_block(first));
                value_type* const p = this->address(first);
                f(p, p + n);
                first += n;
            }
        }

        // Moves the elements at positions `first` to `last` to `dest`, which
        // must be before them. Like `std::move`, but a run of adjacent slots
        // at a time.
        constexpr void shift_left(
            size_type first,
            const size_type last,
            size_type dest
        ) {
            while (first != last) {
                const size_type n = std::min(
                    {last - first, left_in_block(first), left_in_block(dest)}
                );
                value_type* const p = this->address(first);
                std::move(p, p + n, this->address(dest));
                first += n;
                dest += n;
            }
        }

        // Moves the elements at positions `first` to `last` so that they end
        // at `dest_last`, which must be after them. Like
        // `std::move_backward`, but a run of adjacent slots at a time.
        constexpr void shift_right(
            const size_type first,
            size_type last,
            size_type dest_last
        ) {
            while (first != last) {
                // The number of slots from the start of the block up to and
                // including the one before `pos`.
                const auto before = [](const size_type pos) {
                    return (pos - 1) % block_size + 1;
                };
                const size_type n = std::min(
                    {last - first, before(last), before(dest_last)}
                );
                value_type* const p = this->address(last - n);
                std::move_backward(
                    p,
                    p + n,
                    this->address(dest_last - n) + n
                );
                last -= n;
                dest_last -= n;
            }
        }

        // Destroys the elements at positions `first` to `last`.
        constexpr void destroy(
            const size_type first,
            const size_type last
        ) noexcept {
            this->for_each_run(
                first,
                last,
                [&](value_type* p, value_type* const p_end) {
                    for (; p != p_end; ++p) {
                        alloc_traits::destroy(this->alloc, p);
                    }
                }
            );
        }

        // Frees the block in slot `slot`, if there is one.
        constexpr void free_block(const size_type slot) noexcept {
            pointer& block = this->slots()[slot];
            if (block != nullptr) {
                alloc_traits::deallocate(this->alloc, block, block_size);
                block = nullptr;
            }
        }

        // Frees all but one of the unused blocks before the first element.
        constexpr void trim_front() noexcept {
            pointer* const p = this->slots();
            for (
                size_type slot = this->first_block();
                slot > 1 && p[slot - 2] != nullptr;
                --slot
            ) {
                this->free_block(slot - 2);
            }
        }

        // Frees all but one of the unused blocks after the last element.
        constexpr void trim_back() noexcept {
            pointer* const p = this->slots();
            for (
                size_type slot = this->end_block() + 1;
                slot < this->map_size && p[slot] != nullptr;
                ++slot
            ) {
                this->free_block(slot);
            }
        }

        // Frees the map, which must have no blocks left.
        constexpr void free_map() noexcept {
            if (this->map != nullptr) {
                std::destroy_n(this->slots(), this->map_size + 1);
                map_allocator map_alloc(this->alloc);
                map_traits::deallocate(
                    map_alloc,
                    this->map,
                    this->map_size + 1
                );
            }
        }

        // Destroys every element and frees all memory, leaving the deque
        // empty.
        constexpr void release() noexcept {
            this->destroy(this->start, this->start + this->sz);
            for (size_type slot = 0; slot < this->map_size; ++slot) {
                this->free_block(slot);
            }
            this->free_map();
            this->map = nullptr;
            this->map_size = 0;
            this->start = 0;
            this->sz = 0;
        }

        // Takes `other`'s blocks, which this deque's allocator must be able
        // to free. This deque must have no memory of its own.
        constexpr void steal(deque& other) noexcept {
            this->map = std::exchange(other.map, nullptr);
            this->map_size = std::exchange(other.map_size, 0);
            this->start = std::exchange(other.start, 0);
            this->sz = std::exchange(other.sz, 0);
        }

        // Moves the blocks to a new map of `new_size` slots, with the first
        // block in use in slot `new_first`. If allocating the map throws,
        // the deque is unchanged.
        constexpr void replace_map(
            const size_type new_size,
            const size_type new_first
        ) {
            map_allocator map_alloc(this->alloc);
            const map_pointer new_map =
                map_traits::allocate(map_alloc, new_size + 1);
            pointer* const p = std::to_address(new_map);
            for (size_type slot = 0; slot <= new_size; ++slot) {
                std::construct_at(p + slot, nullptr);
            }

            const size_type first = this->first_block();
            for (size_type slot = 0; slot < this->map_size; ++slot) {
                const pointer block = this->slots()[slot];
                if (block != nullptr) {
                    p[slot + new_first - first] = block;
                }
            }

            this->free_map();
            this->map = new_map;
            this->map_size = new_size;
            this->start = new_first * block_size + this->start % block_size;
        }

        // Makes sure the map has `front` slots before the first block in use
        // and `back` slots after the last one.
        constexpr void make_map_room(
            const size_type front,
            const size_type back
        ) {
            const size_type first = this->first_block();
            const size_type end = this->end_block();
            if (front <= first && back <= this->map_size - end) {
                return;
            }

            // Leave as many slots free as are used, half of them at each
            // end, so that this isn't needed again until many more blocks
            // have been added. That is always room for the unused blocks.
            const size_type used = front + (end - first) + back;
            const size_type wanted = std::max(2 * used, min_map_size);
            if (wanted > this->map_size) {
                this->replace_map(wanted, (wanted - used) / 2 + front);
                return;
            }

            const size_type new_first = (this->map_size - used) / 2 + front;
            pointer* const p = this->slots();
            pointer* const p_end = p + this->map_size;
            if (new_first < first) {
                std::rotate(p, p + (first - new_first), p_end);
            } else {
                std::rotate(p, p_end - (new_first - first), p_end);
            }
            this->start = new_first * block_size + this->start % block_size;
        }

        constexpr void check_room(const size_type count) const {
            if (count > this->max_size() - this->sz) {
                throw std::length_error("containers::deque");
            }
        }

        // Makes sure there are blocks for `count` more elements at the front.
        // If allocating one throws, the elements are unchanged.
        constexpr void make_room_front(const size_type count) {
            this->check_room(count);
            const size_type space = this->start % block_size;
            if (count <= space) {
                return;
            }

            const size_type blocks = blocks_for(count - space);
            this->make_map_room(blocks, 0);

            pointer* const p = this->slots();
            const size_type first = this->first_block();
            const size_type spare = this->end_block();
            try {
                for (size_type i = 1; i <= blocks; ++i) {
                    pointer& block = p[first - i];
                    if (block != nullptr) {
                        continue;
                    }
                    if (spare < this->map_size && p[spare] != nullptr) {
                        block = std::exchange(p[spare], nullptr);
                    } else {
                        block =
                            alloc_traits::allocate(this->alloc, block_size);
                    }
                }
            } catch (...) {
                this->trim_front();
                throw;
            }
        }

        // Makes sure there are blocks for `count` more elements at the back.
        // If allocating one throws, the elements are unchanged.
        constexpr void make_room_back(const size_type count) {
            this->check_room(count);
            const size_type blocks =
                blocks_for(this->start + this->sz + count) -
                this->end_block();
            if (blocks == 0) {
                return;
            }

            this->make_map_room(0, blocks);

            pointer* const p = this->slots();
            const size_type first = this->first_block();
            const size_type end = this->end_block();
            try {
                for (size_type i = 0; i < blocks; ++i) {
                    pointer& block = p[end + i];
                    if (block != nullptr) {
                        continue;
                    }
                    if (first != 0 && p[first - 1] != nullptr) {
                        block = std::exchange(p[first - 1], nullptr);
                    } else {
                        block =
                            alloc_traits::allocate(this->alloc, block_size);
                    }
                }
            } catch (...) {
                this->trim_back();
                throw;
            }
        }

        // Constructs `n` elements from position `first` on, calling `make(p)`
        // to construct each one at `p`. If one throws, destroys the ones made
        // so far and rethrows.
        template<typename Make>
        constexpr void construct_n(
            const size_type first,
            const size_type n,
            Make&& make
        ) {
            size_type pos = first;
            try {
                this->for_each_run(
                    first,
                    first + n,
                    [&](value_type* p, value_type* const p_end) {
                        for (; p != p_end; ++p, ++pos) {
                            make(p);
                        }
                    }
                );
            } catch (...) {
                this->destroy(first, pos);
                throw;
            }
        }

        // Adds `n` elements made by `make(p)` at the front, in order. If
        // anything throws, the elements are unchanged.
        template<typename Make>
        constexpr void prepend_with(const size_type n, Make&& make) {
            this->make_room_front(n);
            try {
                this->construct_n(this->start - n, n, make);
            } catch (...) {
                this->trim_front();
                throw;
            }
            this->start -= n;
            this->sz += n;
        }

        // Adds `n` elements made by `make(p)` at the back. If anything
        // throws, the elements are unchanged. Never moves an element, so
        // they don't have to be movable.
        template<typename Make>
        constexpr void append_with(const size_type n, Make&& make) {
            this->make_room_back(n);
            try {
                this->construct_n(this->start + this->sz, n, make);
            } catch (...) {
                this->trim_back();
                throw;
            }
            this->sz += n;
        }

        // Removes the first `n` elements.
        constexpr void drop_front(const size_type n) noexcept {
            this->destroy(this->start, this->start + n);
            this->start += n;
            this->sz -= n;
            this->trim_front();
        }

        // Removes the last `n` elements.
        constexpr void drop_back(const size_type n) noexcept {
            const size_type end = this->start + this->sz;
            this->destroy(end - n, end);
            this->sz -= n;
            this->trim_back();
        }

        // A `make` for the methods above that constructs each element from
        // the next one of `first`.
        template<typename It>
        [[nodiscard]]
        constexpr auto make_from(It& first) {
            return [this, &first](value_type* const p) {
                this->construct(p, *first);
                ++first;
            };
        }

        // Adds the elements of `[first, last)` at the front, in order. If
        // reading or constructing one throws, the elements are unchanged.
        template<typename It, typename Sent>
        constexpr void prepend_from(It first, const Sent last) {
            if constexpr (detail::deque::countable<It, Sent>) {
                const auto n = static_cast<size_type>(
                    std::ranges::distance(first, last)
                );
                this->prepend_with(n, this->make_from(first));
            } else {
                // The length isn't known, so prepend one at a time, which
                // reverses them, then put them back in order.
                const size_type old_sz = this->sz;
                try {
                    for (; first != last; ++first) {
                        this->emplace_front(*first);
                    }
                } catch (...) {
                    this->drop_front(this->sz - old_sz);
                    throw;
                }
                std::reverse(
                    this->begin(),
                    this->iterator_at(this->sz - old_sz)
                );
            }
        }

        // Adds the elements of `[first, last)` at the back. If anything
        // throws, the elements are unchanged.
        template<typename It, typename Sent>
        constexpr void append_from(It first, const Sent last) {
            if constexpr (detail::deque::countable<It, Sent>) {
                const auto n = static_cast<size_type>(
                    std::ranges::distance(first, last)
                );
                this->append_with(n, this->make_from(first));
            } else {
                const size_type old_sz = this->sz;
                try {
                    for (; first != last; ++first) {
                        this->emplace_back(*first);
                    }
                } catch (...) {
                    this->drop_back(this->sz - old_sz);
                    throw;
                }
            }
        }

        // Whether index `i` is nearer to the front, so that inserting or
        // erasing there should move the elements before it.
        [[nodiscard]]
        constexpr auto is_near_front(
            const size_type i
        ) const noexcept -> bool {
            return i < this->sz - i;
        }

        // Moves the elements of `added` in before index `i`, which must not be
        // at either end. If allocating throws, the elements are unchanged.
        constexpr void splice(const size_type i, deque& added) {
            const size_type n = added.sz;
            const auto from = [](deque& deq, const size_type index) {
                return std::make_move_iterator(deq.iterator_at(index));
            };

            if (this->is_near_front(i)) {
                // Make every block now, so that iterators stay valid.
                this->make_room_front(n);
                const size_type old_start = this->start;
                if (n <= i) {
                    this->prepend_from(from(*this, 0), from(*this, n));
                    this->shift_left(old_start + n, old_start + i, old_start);
                    std::move(
                        added.begin(),
                        added.end(),
                        this->iterator_at(i)
                    );
                } else {
                    // Some of the added elements go before the old start.
                    const iterator old_begin = this->begin();
                    this->prepend_from(from(added, 0), from(added, n - i));
                    this->prepend_from(
                        std::make_move_iterator(old_begin),
                        std::make_move_iterator(
                            old_begin + static_cast<difference_type>(i)
                        )
                    );
                    std::move(
                        added.iterator_at(n - i),
                        added.end(),
                        old_begin
                    );
                }
                return;
            }

            this->make_room_back(n);
            const size_type old_sz = this->sz;
            const size_type old_end = this->start + old_sz;
            const size_type after = old_sz - i;
            if (n <= after) {
                this->append_from(
                    from(*this, old_sz - n),
                    from(*this, old_sz)
                );
                this->shift_right(this->start + i, old_end - n, old_end);
                std::move(added.begin(), added.end(), this->iterator_at(i));
            } else {
                // Some of the added elements go after the old end.
                this->append_from(from(added, after), from(added, n));
                this->append_from(from(*this, i), from(*this, old_sz));
                std::move(
                    added.begin(),
                    added.iterator_at(after),
                    this->iterator_at(i)
                );
            }
        }

        // Inserts elements before index `i`. `prepend(deq)` and `append(deq)`
        // must add them to either end of `deq`; only one is called, once.
        //
        // In the middle, the elements are made in a deque of their own first,
        // so a failure to make them has no effect, and they may be copies of
        // an element that has to move.
        template<typename Prepend, typename Append>
        constexpr auto insert_with(
            const size_type i,
            Prepend&& prepend,
            Append&& append
        ) -> iterator {
            if (i == this->sz) {
                append(*this);
            } else if (i == 0) {
                prepend(*this);
            } else {
                deque added(this->alloc);
                append(added);
                if (!added.empty()) {
                    this->splice(i, added);
                }
            }
            return this->iterator_at(i);
        }

        // Inserts the elements of `[first, last)` before index `i`.
        template<typename It, typename Sent>
        constexpr auto insert_from(
            const size_type i,
            It first,
            const Sent last
        ) -> iterator {
            return this->insert_with(
                i,
                [&](deque& deq) { deq.prepend_from(std::move(first), last); },
                [&](deque& deq) { deq.append_from(std::move(first), last); }
            );
        }

        // Replaces the elements with those of `[first, last)`.
        template<typename It, typename Sent>
        constexpr void assign_from(It first, const Sent last) {
            size_type i = 0;
            for (
                iterator it = this->begin();
                i < this->sz && first != last;
                ++i, ++it, ++first
            ) {
                *it = *first;
            }

            if (i < this->sz) {
                this->drop_back(this->sz - i);
            } else {
                this->append_from(std::move(first), last);
            }
        }

        // Resizes to `n` elements, making new ones with `make(p)`.
        template<typename Make>
        constexpr void resize_with(const size_type n, Make&& make) {
            if (n <= this->sz) {
                this->drop_back(this->sz - n);
            } else {
                this->append_with(n - this->sz, make);
            }
        }

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr deque() noexcept(noexcept(allocator_type()))
            : deque(allocator_type()) {}

        constexpr explicit deque(const allocator_type& alloc) noexcept
            : alloc(alloc), map(nullptr), map_size(0), start(0), sz(0) {}

        // `n` value-initialized elements.
        constexpr explicit deque(
            const size_type n,
            const allocator_type& alloc = allocator_type()
        ) : deque(alloc) {
            this->append_with(n, [&](value_type* const p) {
                this->construct(p);
            });
        }

        // `n` copies of `value`.
        constexpr deque(
            const size_type n,
            const value_type& value,
            const allocator_type& alloc = allocator_type()
        ) : deque(alloc) {
            this->append_with(n, [&](value_type* const p) {
                this->construct(p, value);
            });
        }

        template<std::input_iterator InputIt>
        constexpr deque(
            InputIt first,
            InputIt last,
            const allocator_type& alloc = allocator_type()
        ) : deque(alloc) {
            this->append_from(std::move(first), std::move(last));
        }

        template<detail::deque::container_compatible_range<T> R>
        constexpr deque(
            std::from_range_t,
            R&& range,
            const allocator_type& alloc = allocator_type()
        ) : deque(alloc) {
            this->append_range(std::forward<R>(range));
        }

        constexpr deque(
            const std::initializer_list<value_type> values,
            const allocator_type& alloc = allocator_type()
        ) : deque(alloc) {
            this->append_from(values.begin(), values.end());
        }

        constexpr deque(const deque& other)
            : deque(
                other,
                alloc_traits::select_on_container_copy_construction(
                    other.alloc
                )
            ) {}

        constexpr deque(
            const deque& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : deque(alloc) {
            this->append_from(other.begin(), other.end());
        }

        constexpr deque(deque&& other) noexcept
            : alloc(std::move(other.alloc)),
              map(std::exchange(other.map, nullptr)),
              map_size(std::exchange(other.map_size, 0)),
              start(std::exchange(other.start, 0)),
              sz(std::exchange(other.sz, 0)) {}

        // Takes `other`'s blocks if `alloc` can free them, and otherwise
        // moves its elements one by one, leaving them moved-from in `other`.
        constexpr deque(
            deque&& other,
            const std::type_identity_t<allocator_type>& alloc
        ) : deque(alloc) {
            if (
                alloc_traits::is_always_equal::value ||
                this->alloc == other.alloc
            ) {
                this->steal(other);
            } else {
                this->append_from(
                    std::make_move_iterator(other.begin()),
                    std::make_move_iterator(other.end())
                );
            }
        }

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~deque() { this->release(); }

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(const deque& other) -> deque& {
            if (this == std::addressof(other)) {
                return *this;
            }

            if constexpr (
                alloc_traits::propagate_on_container_copy_assignment::value
            ) {
                // The old blocks must be freed by the allocator that made
                // them.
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

        constexpr auto operator=(deque&& other) noexcept(
            alloc_traits::propagate_on_container_move_assignment::value ||
            alloc_traits::is_always_equal::value
        ) -> deque& {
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
                // This allocator can't free `other`'s blocks, so move the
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
        ) -> deque& {
            this->assign_from(values.begin(), values.end());
            return *this;
        }

        // Only an index less than `size()` may be used.
        [[nodiscard]]
        constexpr auto operator[](const size_type pos) noexcept -> reference {
            return *this->address(this->start + pos);
        }

        [[nodiscard]]
        constexpr auto operator[](
            const size_type pos
        ) const noexcept -> const_reference {
            return *this->address(this->start + pos);
        }

        // ── Methods ─────────────────────────────────────────────────────────
        // `value` may be an element of this deque.
        constexpr void assign(const size_type n, const value_type& value) {
            this->for_each_run(
                this->start,
                this->start + std::min(n, this->sz),
                [&](value_type* const p, value_type* const p_end) {
                    std::fill(p, p_end, value);
                }
            );
            this->resize(n, value);
        }

        template<std::input_iterator InputIt>
        constexpr void assign(InputIt first, InputIt last) {
            this->assign_from(std::move(first), std::move(last));
        }

        constexpr void assign(const std::initializer_list<value_type> values) {
            this->assign_from(values.begin(), values.end());
        }

        template<detail::deque::container_compatible_range<T> R>
        constexpr void assign_range(R&& range) {
            this->assign_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        [[nodiscard]]
        constexpr auto get_allocator() const noexcept -> allocator_type {
            return this->alloc;
        }

        [[nodiscard]]
        constexpr auto at(const size_type pos) -> reference {
            if (pos >= this->sz) [[unlikely]] {
                throw std::out_of_range("containers::deque::at");
            }
            return (*this)[pos];
        }

        [[nodiscard]]
        constexpr auto at(const size_type pos) const -> const_reference {
            if (pos >= this->sz) [[unlikely]] {
                throw std::out_of_range("containers::deque::at");
            }
            return (*this)[pos];
        }

        // Only a non-empty deque has a first element.
        [[nodiscard]]
        constexpr auto front() noexcept -> reference { return (*this)[0]; }

        [[nodiscard]]
        constexpr auto front() const noexcept -> const_reference {
            return (*this)[0];
        }

        // Only a non-empty deque has a last element.
        [[nodiscard]]
        constexpr auto back() noexcept -> reference {
            return (*this)[this->sz - 1];
        }

        [[nodiscard]]
        constexpr auto back() const noexcept -> const_reference {
            return (*this)[this->sz - 1];
        }

        [[nodiscard]]
        constexpr auto begin() noexcept -> iterator {
            return iterator(this->slots(), this->start);
        }

        [[nodiscard]]
        constexpr auto begin() const noexcept -> const_iterator {
            return const_iterator(this->slots(), this->start);
        }

        [[nodiscard]]
        constexpr auto cbegin() const noexcept -> const_iterator {
            return this->begin();
        }

        [[nodiscard]]
        constexpr auto end() noexcept -> iterator {
            return iterator(this->slots(), this->start + this->sz);
        }

        [[nodiscard]]
        constexpr auto end() const noexcept -> const_iterator {
            return const_iterator(this->slots(), this->start + this->sz);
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
        constexpr auto empty() const noexcept -> bool { return this->sz == 0; }

        [[nodiscard]]
        constexpr auto size() const noexcept -> size_type { return this->sz; }

        // The most elements the allocator could provide, and that memory
        // could hold.
        [[nodiscard]]
        constexpr auto max_size() const noexcept -> size_type {
            return std::min<size_type>(
                alloc_traits::max_size(this->alloc),
                static_cast<size_type>(
                    std::numeric_limits<difference_type>::max()
                ) / sizeof(value_type)
            );
        }

        // Grows with value-initialized elements, or shrinks from the end. If
        // growing throws, the deque is unchanged.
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

        // Frees the unused blocks and shrinks the map to fit the others.
        // Never moves an element, so references stay valid.
        constexpr void shrink_to_fit() {
            if (this->sz == 0) {
                this->release();
                return;
            }

            const size_type first = this->first_block();
            const size_type end = this->end_block();
            if (first != 0) {
                this->free_block(first - 1);
            }
            if (end != this->map_size) {
                this->free_block(end);
            }
            if (this->map_size != end - first) {
                this->replace_map(end - first, 0);
            }
        }

        constexpr void clear() noexcept { this->drop_back(this->sz); }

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

        // `value` may be an element of this deque: the copies are made before
        // any element moves.
        constexpr auto insert(
            const const_iterator position,
            const size_type n,
            const value_type& value
        ) -> iterator {
            this->check_room(n);
            const auto make_in = [&value](deque& deq) {
                return [&](value_type* const p) { deq.construct(p, value); };
            };
            return this->insert_with(
                static_cast<size_type>(position - this->cbegin()),
                [&](deque& deq) { deq.prepend_with(n, make_in(deq)); },
                [&](deque& deq) { deq.append_with(n, make_in(deq)); }
            );
        }

        template<std::input_iterator InputIt>
        constexpr auto insert(
            const const_iterator position,
            InputIt first,
            InputIt last
        ) -> iterator {
            return this->insert_from(
                static_cast<size_type>(position - this->cbegin()),
                std::move(first),
                std::move(last)
            );
        }

        constexpr auto insert(
            const const_iterator position,
            const std::initializer_list<value_type> values
        ) -> iterator {
            return this->insert(position, values.begin(), values.end());
        }

        template<detail::deque::container_compatible_range<T> R>
        constexpr auto insert_range(
            const const_iterator position,
            R&& range
        ) -> iterator {
            return this->insert_from(
                static_cast<size_type>(position - this->cbegin()),
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        // Adds the element at the nearer end, where the arguments may still
        // refer to any element, then shifts the ones in between over it.
        template<typename... Args>
        constexpr auto emplace(
            const const_iterator position,
            Args&&... args
        ) -> iterator {
            const auto i = static_cast<size_type>(position - this->cbegin());

            if (this->is_near_front(i)) {
                this->emplace_front(std::forward<Args>(args)...);
                if (i != 0) {
                    value_type made(std::move(this->front()));
                    this->shift_left(
                        this->start + 1,
                        this->start + i + 1,
                        this->start
                    );
                    (*this)[i] = std::move(made);
                }
            } else {
                const bool at_end = i == this->sz;
                this->emplace_back(std::forward<Args>(args)...);
                if (!at_end) {
                    const size_type end = this->start + this->sz;
                    value_type made(std::move(this->back()));
                    this->shift_right(this->start + i, end - 1, end);
                    (*this)[i] = std::move(made);
                }
            }
            return this->iterator_at(i);
        }

        template<typename... Args>
        constexpr auto emplace_front(Args&&... args) -> reference {
            // In the middle of a block, there is always room.
            if (this->start % block_size == 0) {
                this->make_room_front(1);
            }
            value_type* const p = this->address(this->start - 1);
            this->construct(p, std::forward<Args>(args)...);
            --this->start;
            ++this->sz;
            return *p;
        }

        template<typename... Args>
        constexpr auto emplace_back(Args&&... args) -> reference {
            // In the middle of a block, there is always room.
            if ((this->start + this->sz) % block_size == 0) {
                this->make_room_back(1);
            }
            value_type* const p = this->address(this->start + this->sz);
            this->construct(p, std::forward<Args>(args)...);
            ++this->sz;
            return *p;
        }

        constexpr void push_front(const value_type& value) {
            this->emplace_front(value);
        }

        constexpr void push_front(value_type&& value) {
            this->emplace_front(std::move(value));
        }

        // Adds the elements of `range` at the front, in the same order.
        template<detail::deque::container_compatible_range<T> R>
        constexpr void prepend_range(R&& range) {
            this->prepend_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        constexpr void push_back(const value_type& value) {
            this->emplace_back(value);
        }

        constexpr void push_back(value_type&& value) {
            this->emplace_back(std::move(value));
        }

        template<detail::deque::container_compatible_range<T> R>
        constexpr void append_range(R&& range) {
            this->append_from(
                std::ranges::begin(range),
                std::ranges::end(range)
            );
        }

        // Only a non-empty deque has a first element to remove.
        constexpr void pop_front() noexcept {
            alloc_traits::destroy(this->alloc, this->address(this->start));
            ++this->start;
            --this->sz;
            // Only leaving a block can make one unused.
            if (this->start % block_size == 0) {
                this->trim_front();
            }
        }

        // Only a non-empty deque has a last element to remove.
        constexpr void pop_back() noexcept {
            --this->sz;
            const size_type end = this->start + this->sz;
            alloc_traits::destroy(this->alloc, this->address(end));
            // Only leaving a block can make one unused.
            if (end % block_size == 0) {
                this->trim_back();
            }
        }

        constexpr auto erase(const const_iterator position) -> iterator {
            return this->erase(position, position + 1);
        }

        // Moves the elements before the erased ones or those after them,
        // whichever are fewer. Erasing at either end moves none, so it only
        // invalidates iterators and references to the erased elements, and
        // `end()` when the last element is one of them.
        constexpr auto erase(
            const const_iterator first,
            const const_iterator last
        ) -> iterator {
            const auto i = static_cast<size_type>(first - this->cbegin());
            const auto count = static_cast<size_type>(last - first);
            if (count == 0) {
                return this->iterator_at(i);
            }

            const size_type gap = this->start + i;
            const size_type gap_end = gap + count;
            if (i < this->sz - count - i) {
                this->shift_right(this->start, gap, gap_end);
                this->drop_front(count);
            } else {
                this->shift_left(gap_end, this->start + this->sz, gap);
                this->drop_back(count);
            }
            return this->iterator_at(i);
        }

        // Iterators and references stay valid, and refer to the same elements
        // in the other deque.
        constexpr void swap(deque& other) noexcept(
            alloc_traits::propagate_on_container_swap::value ||
            alloc_traits::is_always_equal::value
        ) {
            using std::swap;
            if constexpr (alloc_traits::propagate_on_container_swap::value) {
                swap(this->alloc, other.alloc);
            }
            swap(this->map, other.map);
            swap(this->map_size, other.map_size);
            swap(this->start, other.start);
            swap(this->sz, other.sz);
        }
    };

    // ── Deduction Guides ────────────────────────────────────────────────────
    template<
        std::input_iterator InputIt,
        detail::deque::allocator_like Alloc =
            std::allocator<std::iter_value_t<InputIt>>
    >
    deque(InputIt, InputIt, Alloc = Alloc())
        -> deque<std::iter_value_t<InputIt>, Alloc>;

    template<
        std::ranges::input_range R,
        detail::deque::allocator_like Alloc =
            std::allocator<std::ranges::range_value_t<R>>
    >
    deque(std::from_range_t, R&&, Alloc = Alloc())
        -> deque<std::ranges::range_value_t<R>, Alloc>;

    // ── Operators ───────────────────────────────────────────────────────────
    template<typename T, typename Allocator>
    requires std::equality_comparable<T>
    [[nodiscard]]
    constexpr auto operator==(
        const deque<T, Allocator>& lhs,
        const deque<T, Allocator>& rhs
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
        const deque<T, Allocator>& lhs,
        const deque<T, Allocator>& rhs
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
        deque<T, Allocator>& lhs,
        deque<T, Allocator>& rhs
    ) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }

    // Removes every element equal to `value`, and returns how many.
    template<typename T, typename Allocator, typename U = T>
    constexpr auto erase(
        deque<T, Allocator>& deq,
        const U& value
    ) -> typename deque<T, Allocator>::size_type {
        using size_type = deque<T, Allocator>::size_type;
        const auto it = std::remove(deq.begin(), deq.end(), value);
        const auto removed = static_cast<size_type>(deq.end() - it);
        deq.erase(it, deq.end());
        return removed;
    }

    // Removes every element for which `pred` is true, and returns how many.
    template<typename T, typename Allocator, typename Predicate>
    constexpr auto erase_if(
        deque<T, Allocator>& deq,
        Predicate pred
    ) -> typename deque<T, Allocator>::size_type {
        using size_type = deque<T, Allocator>::size_type;
        const auto it = std::remove_if(deq.begin(), deq.end(), pred);
        const auto removed = static_cast<size_type>(deq.end() - it);
        deq.erase(it, deq.end());
        return removed;
    }
} // namespace containers

namespace containers::pmr {
    // ── Type Aliases ────────────────────────────────────────────────────────
    template<typename T>
    using deque =
        containers::deque<T, std::pmr::polymorphic_allocator<T>>;
} // namespace containers::pmr

#endif // #ifndef CONTAINERS_DEQUE_HPP
