#ifndef CONTAINERS_DETAIL_INPLACE_VECTOR_STORAGE_HPP
#define CONTAINERS_DETAIL_INPLACE_VECTOR_STORAGE_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <memory>
#include <type_traits>
#include <utility>

// Local Includes
#include "containers/detail/inplace_vector/concepts.hpp"

namespace containers::detail::inplace_vector {
    // ── `struct block` Definition ───────────────────────────────────────────
    // An array of `N` elements that can be made without a default
    // constructor.
    template<typename T, std::size_t N>
    struct block {
        // ── Fields ──────────────────────────────────────────────────────────
        T items[N];

        // ── Constructors ────────────────────────────────────────────────────
        // `N` value-initialized elements.
        constexpr block() : items{} {}

        // `N` elements made from `value`, which is moved from repeatedly, so
        // only the first is sure to have its value.
        template<std::size_t... I>
        constexpr block(std::index_sequence<I...>, T& value)
            : items{(static_cast<void>(I), T(std::move(value)))...} {}
    };

    // ── `class storage` Definition ──────────────────────────────────────────
    // Room for `N` contiguous elements, and how many there are.
    //
    // This only does the bookkeeping. Its owner says when elements are made
    // and destroyed, and must destroy them all before the storage goes away.
    // Elements must be made in order: one at position `i` needs those before
    // it to be there.
    //
    // At run time the elements are always in `buffer`. Current compilers
    // can't use an array with only some elements alive in a constant
    // expression, so there it depends on `T`:
    //
    // - If destroying a `T` is trivial, making the first element fills the
    //   whole buffer, and later ones replace what is there. The storage can
    //   then be the value of a `constexpr` variable. Filling it needs a `T`
    //   with a `constexpr` default constructor or a move constructor.
    // - Otherwise, the elements are on the heap (see the specialization).
    template<
        typename T,
        std::size_t N,
        bool = std::is_trivially_destructible_v<T>
    >
    class storage {
    private:
        // ── `struct empty` Definition ───────────────────────────────────────
        struct empty {};

        // ── `union buffer_type` Definition ──────────────────────────────────
        union buffer_type {
            // ── Fields ──────────────────────────────────────────────────────
            // Active until there is an element, but only in constant
            // expressions, where a union needs an active member to be copied.
            struct empty none;

            struct block<T, N> elements;

            // ── Constructors ────────────────────────────────────────────────
            constexpr buffer_type() noexcept {
                if consteval {
                    std::construct_at(std::addressof(this->none));
                }
            }
        };

        // ── Fields ──────────────────────────────────────────────────────────
        buffer_type buffer;

        std::size_t count = 0;

    public:
        // ── Methods ─────────────────────────────────────────────────────────
        // In a constant expression, null while there are no elements.
        [[nodiscard]]
        constexpr auto data() noexcept -> T* {
            if consteval {
                if (this->count == 0) {
                    return nullptr;
                }
            }
            return this->buffer.elements.items;
        }

        [[nodiscard]]
        constexpr auto data() const noexcept -> const T* {
            if consteval {
                if (this->count == 0) {
                    return nullptr;
                }
            }
            return this->buffer.elements.items;
        }

        [[nodiscard]]
        constexpr auto size() const noexcept -> std::size_t {
            return this->count;
        }

        // Only records the new size. The caller must already have made or
        // destroyed the elements.
        constexpr void set_size(const std::size_t n) noexcept {
            this->count = n;
        }

        // Makes the element at position `size()`, which must be less than
        // `N`. Doesn't change the size.
        template<typename... Args>
        constexpr auto construct(Args&&... args) -> T& {
            if consteval {
                if (this->count == 0) {
                    const auto elements = std::addressof(
                        this->buffer.elements
                    );
                    if constexpr (constant_default_constructible<T>) {
                        std::construct_at(elements);
                    } else if constexpr (std::is_move_constructible_v<T>) {
                        T value(std::forward<Args>(args)...);
                        std::construct_at(
                            elements,
                            std::make_index_sequence<N>(),
                            value
                        );
                        return elements->items[0];
                    }
                }
            }
            return *std::construct_at(
                this->buffer.elements.items + this->count,
                std::forward<Args>(args)...
            );
        }

        // Does nothing, since destroying a `T` is trivial. In a constant
        // expression, that also keeps the whole buffer alive.
        constexpr void destroy(std::size_t) noexcept {}
    };

    // For a `T` that isn't trivial to destroy. In a constant expression, the
    // elements are on the heap, which can't outlive the expression, so only
    // an empty storage can be the value of a `constexpr` variable.
    template<typename T, std::size_t N>
    requires (N != 0)
    class storage<T, N, false> {
    private:
        // ── `union buffer_type` Definition ──────────────────────────────────
        union buffer_type {
            // ── Fields ──────────────────────────────────────────────────────
            // Only used in constant expressions. Null until there is an
            // element.
            T* heap;

            struct block<T, N> elements;

            // ── Constructors ────────────────────────────────────────────────
            constexpr buffer_type() noexcept {
                if consteval {
                    std::construct_at(std::addressof(this->heap), nullptr);
                }
            }

            // ── Destructor ──────────────────────────────────────────────────
            constexpr ~buffer_type() {}
        };

        // ── Fields ──────────────────────────────────────────────────────────
        buffer_type buffer;

        std::size_t count = 0;

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr storage() noexcept = default;

        storage(const storage&) = delete;

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~storage() {
            if consteval {
                if (this->buffer.heap != nullptr) {
                    std::allocator<T>().deallocate(this->buffer.heap, N);
                }
            }
        }

        // ── Operators ───────────────────────────────────────────────────────
        auto operator=(const storage&) -> storage& = delete;

        // ── Methods ─────────────────────────────────────────────────────────
        // In a constant expression, null until there has been an element.
        [[nodiscard]]
        constexpr auto data() noexcept -> T* {
            if consteval {
                return this->buffer.heap;
            }
            return this->buffer.elements.items;
        }

        [[nodiscard]]
        constexpr auto data() const noexcept -> const T* {
            if consteval {
                return this->buffer.heap;
            }
            return this->buffer.elements.items;
        }

        [[nodiscard]]
        constexpr auto size() const noexcept -> std::size_t {
            return this->count;
        }

        // Only records the new size. The caller must already have made or
        // destroyed the elements.
        constexpr void set_size(const std::size_t n) noexcept {
            this->count = n;
        }

        // Makes the element at position `size()`, which must be less than
        // `N`. Doesn't change the size.
        template<typename... Args>
        constexpr auto construct(Args&&... args) -> T& {
            if consteval {
                if (this->buffer.heap == nullptr) {
                    this->buffer.heap = std::allocator<T>().allocate(N);
                }
            }
            return *std::construct_at(
                this->data() + this->count,
                std::forward<Args>(args)...
            );
        }

        constexpr void destroy(const std::size_t pos) noexcept {
            std::destroy_at(this->data() + pos);
        }
    };

    // Holds nothing, and is an empty class. It never has an element, so the
    // methods that need one must not be called.
    template<typename T, bool TriviallyDestructible>
    class storage<T, 0, TriviallyDestructible> {
    public:
        // ── Methods ─────────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto data() noexcept -> T* { return nullptr; }

        [[nodiscard]]
        constexpr auto data() const noexcept -> const T* { return nullptr; }

        [[nodiscard]]
        constexpr auto size() const noexcept -> std::size_t { return 0; }

        constexpr void set_size(std::size_t) noexcept {}

        template<typename... Args>
        constexpr auto construct(Args&&...) -> T& { std::unreachable(); }

        constexpr void destroy(std::size_t) noexcept { std::unreachable(); }
    };
} // namespace containers::detail::inplace_vector

#endif // #ifndef CONTAINERS_DETAIL_INPLACE_VECTOR_STORAGE_HPP
