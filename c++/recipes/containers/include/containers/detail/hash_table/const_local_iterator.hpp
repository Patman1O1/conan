#ifndef CONTAINERS_DETAIL_HASH_TABLE_CONST_LOCAL_ITERATOR_HPP
#define CONTAINERS_DETAIL_HASH_TABLE_CONST_LOCAL_ITERATOR_HPP

// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <stdexcept>

// Local Includes
#include "containers/detail/hash_table/bucket_index.hpp"
#include "containers/detail/hash_table/node.hpp"
#include "containers/detail/hash_table/node_base.hpp"

namespace containers {
    // ── `class hash_table` Forward Declaration ──────────────────────────────
    template<typename, typename, typename, typename>
    class hash_table;
} // namespace containers

namespace containers::detail::hash_table {
    // ── `class const_local_iterator` Definition ─────────────────────────────
    // Visits the elements in one bucket of a table. Rehashing invalidates it,
    // because that changes which elements share a bucket.
    template<typename T, typename Allocator = std::allocator<T>>
    class const_local_iterator {
    public:
        // ── Type Aliases (Public) ───────────────────────────────────────────
        using value_type = T;

        using difference_type = std::ptrdiff_t;

        using allocator_type = Allocator;

        using ator_traits = std::allocator_traits<allocator_type>;

        using reference = const value_type&;

        using pointer = typename ator_traits::const_pointer;

        using iterator_category = std::forward_iterator_tag;

        using iterator_concept = std::forward_iterator_tag;

    private:
        // ── Friends ─────────────────────────────────────────────────────────
        template<typename, typename, typename, typename>
        friend class containers::hash_table;

        // ── Fields ──────────────────────────────────────────────────────────
        // Null at the end of the bucket.
        const node_base* node_;

        // The number of buckets in the table, which tells whether the next
        // node is still in this bucket.
        std::size_t bucket_count_;

        // ── Constructor (Private) ───────────────────────────────────────────
        explicit constexpr const_local_iterator(
            const node_base* const node,
            const std::size_t bucket_count
        ) noexcept : node_(node), bucket_count_(bucket_count) {}

        // ── Methods (Private) ───────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto bucket_index_of(
            const node_base& node
        ) const noexcept -> std::size_t {
            return bucket_index(node.hash, this->bucket_count_);
        }

    public:
        // ── Constructors (Public) ───────────────────────────────────────────
        constexpr const_local_iterator() noexcept : node_(nullptr),
                                                    bucket_count_(0) {}

        // ── Operators ───────────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto operator==(
            const const_local_iterator&
        ) const noexcept -> bool = default;

        constexpr auto operator++() noexcept -> const_local_iterator& {
            if (!this->has_value()) {
                return *this;
            }

            const std::size_t index = this->bucket_index_of(*this->node_);
            this->node_ = this->node_->next;
            if (
                this->has_value() &&
                this->bucket_index_of(*this->node_) != index
            ) {
                this->node_ = nullptr;
            }
            return *this;
        }

        constexpr auto operator++(int) noexcept -> const_local_iterator {
            const_local_iterator tmp = *this;
            ++*this;
            return tmp;
        }

        [[nodiscard]]
        constexpr auto operator*() const noexcept -> reference {
            return static_cast<const node<value_type>*>(this->node_)->value;
        }

        [[nodiscard]]
        constexpr auto operator->() const noexcept -> pointer {
            return std::pointer_traits<pointer>::pointer_to(**this);
        }

        // ── Methods ─────────────────────────────────────────────────────────
        // Whether this refers to an element, and not to the end.
        [[nodiscard]]
        constexpr auto has_value() const noexcept -> bool {
            return this->node_ != nullptr;
        }

        [[nodiscard]]
        constexpr auto value() const -> reference {
            if (!this->has_value()) {
                throw std::runtime_error("Cannot dereference end iterator");
            }
            return **this;
        }

        [[nodiscard]]
        constexpr auto try_value(
        ) const noexcept
        -> std::optional<std::reference_wrapper<const value_type>> {
            if (!this->has_value()) {
                return std::nullopt;
            }
            return **this;
        }

        [[nodiscard]]
        constexpr auto next() -> reference {
            reference current = this->value();
            ++*this;
            return current;
        }

        [[nodiscard]]
        constexpr auto try_next(
        ) noexcept
        -> std::optional<std::reference_wrapper<const value_type>> {
            auto current = this->try_value();
            ++*this;
            return current;
        }
    };
} // namespace containers::detail::hash_table

#endif // #ifndef CONTAINERS_DETAIL_HASH_TABLE_CONST_LOCAL_ITERATOR_HPP
