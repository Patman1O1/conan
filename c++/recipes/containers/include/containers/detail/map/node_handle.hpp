#ifndef CONTAINERS_DETAIL_MAP_NODE_HANDLE_HPP
#define CONTAINERS_DETAIL_MAP_NODE_HANDLE_HPP

// ISO C++ Includes
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>

// Local Includes
#include "containers/detail/map/node.hpp"

namespace containers {
    // ── `class map` Forward Declaration ─────────────────────────────────────
    template<typename, typename, typename, typename>
    class map;
} // namespace containers

namespace containers::detail::map {
    // ── `class node_handle` Definition ──────────────────────────────────────
    // Owns a node taken out of a map, so its key can be changed, or its
    // element moved to another map, without copying it.
    template<
        typename Key,
        typename T,
        typename Allocator = std::allocator<std::pair<const Key, T>>
    >
    class node_handle {
    public:
        // ── Type Aliases (Public) ───────────────────────────────────────────
        using key_type = Key;

        using mapped_type = T;

        using allocator_type = Allocator;

        using ator_traits = std::allocator_traits<allocator_type>;

    private:
        // ── Type Aliases (Private) ──────────────────────────────────────────
        using container_node_type = struct node<std::pair<const Key, T>>;

        using node_allocator_type =
            ator_traits::template rebind_alloc<container_node_type>;

        using node_ator_traits = std::allocator_traits<node_allocator_type>;

        using container_node_pointer = node_ator_traits::pointer;

        // ── Friends ─────────────────────────────────────────────────────────
        template<typename, typename, typename, typename>
        friend class containers::map;

        // ── Fields ──────────────────────────────────────────────────────────
        container_node_type* node_;

        // Has a value exactly when `node_` isn't null.
        std::optional<allocator_type> alloc_;

        // ── Constructors (Private) ──────────────────────────────────────────
        explicit constexpr node_handle(
            container_node_type* const node,
            const allocator_type& alloc
        ) noexcept : node_(node), alloc_(alloc) {}

        // ── Static Methods (Private) ────────────────────────────────────────
        // Destroys the value and frees the node. The node's destructor would
        // destroy the value again, so it isn't run.
        static constexpr void free_node(
            allocator_type& alloc,
            container_node_type* const node
        ) noexcept {
            ator_traits::destroy(alloc, std::addressof(node->value));

            node_allocator_type node_alloc(alloc);
            node_ator_traits::deallocate(
                node_alloc,
                std::pointer_traits<container_node_pointer>::pointer_to(
                    *node
                ),
                1
            );
        }

        // ── Methods (Private) ───────────────────────────────────────────────
        constexpr void reset() noexcept {
            if (!this->empty()) {
                allocator_type alloc(*this->alloc_);
                free_node(alloc, this->release());
            }
        }

        // Gives up the node without freeing it.
        constexpr auto release() noexcept -> container_node_type* {
            this->alloc_.reset();
            return std::exchange(this->node_, nullptr);
        }

    public:
        // ── Constructors ────────────────────────────────────────────────────
        constexpr node_handle() noexcept : node_(nullptr),
                                           alloc_(std::nullopt) {}

        constexpr node_handle(const node_handle&) = delete;

        constexpr node_handle(
            node_handle&& other
        ) noexcept : node_(std::exchange(other.node_, nullptr)),
                     alloc_(std::exchange(other.alloc_, std::nullopt)) {}

        // ── Destructor ──────────────────────────────────────────────────────
        constexpr ~node_handle() noexcept { this->reset(); }

        // ── Operators ───────────────────────────────────────────────────────
        constexpr auto operator=(const node_handle&) -> node_handle& = delete;

        constexpr auto operator=(
            node_handle&& other
        ) noexcept -> node_handle& {
            if (this == &other) [[unlikely]] {
                return *this;
            }

            // The allocator goes with the node it must free. Emplacing it
            // needs no assignment, which allocators may not have.
            this->reset();
            if (!other.empty()) {
                this->alloc_.emplace(std::move(*other.alloc_));
                this->node_ = other.release();
            }
            return *this;
        }

        [[nodiscard]]
        explicit constexpr operator bool() const noexcept {
            return !this->empty();
        }

        // ── Methods (Public) ────────────────────────────────────────────────
        [[nodiscard]]
        constexpr auto empty() const noexcept -> bool {
            return this->node_ == nullptr;
        }

        [[nodiscard]]
        constexpr auto try_get_allocator(
        ) const noexcept -> std::optional<allocator_type> {
            return this->alloc_;
        }

        [[nodiscard]]
        constexpr auto get_allocator() const -> allocator_type {
            return this->alloc_.value();
        }

        [[nodiscard]]
        constexpr auto try_key(
        ) const noexcept -> std::optional<std::reference_wrapper<key_type>> {
            if (this->empty()) {
                return std::nullopt;
            }

            return this->key();
        }

        // The key can be changed, as it isn't in a map to be put out of
        // order. The language doesn't allow that in a constant expression,
        // where the key can only be read.
        [[nodiscard]]
        constexpr auto key() const -> key_type& {
            if (this->empty()) {
                throw std::runtime_error("Cannot access an empty node's key.");
            }
            return const_cast<key_type&>(this->node_->value.first);
        }

        [[nodiscard]]
        constexpr auto try_mapped(
        ) const noexcept
        -> std::optional<std::reference_wrapper<mapped_type>> {
            if (this->empty()) {
                return std::nullopt;
            }

            return this->node_->value.second;
        }

        [[nodiscard]]
        constexpr auto mapped() const -> mapped_type& {
            if (this->empty()) {
                throw std::runtime_error(
                    "Cannot access an empty node's mapped value."
                );
            }
            return this->node_->value.second;
        }

        constexpr void swap(node_handle& other) noexcept {
            node_handle old = std::move(*this);
            *this = std::move(other);
            other = std::move(old);
        }

        friend constexpr void swap(
            node_handle& lhs,
            node_handle& rhs
        ) noexcept { lhs.swap(rhs); }
    };
} // namespace containers::detail::map

#endif // #ifndef CONTAINERS_DETAIL_MAP_NODE_HANDLE_HPP
