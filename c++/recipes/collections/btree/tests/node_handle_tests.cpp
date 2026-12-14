// ISO C Includes

// ISO C++ Includes
#include <memory>
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gtest/gtest.h>
#include <gmock/gmock.h>

// Local Includes
#include "collections/detail/btree/node_handle.hpp"

namespace collections::detail::btree::node_handle_testing {
    // ── `struct access_tag` Definition ──────────────────────────────────────
    // Selects the `btree` specialization below, which these tests use to reach
    // `node_handle`'s private members the way a tree would.
    struct access_tag {};
} // namespace collections::detail::btree::node_handle_testing

namespace collections {
    // ── `class btree` Specialization ────────────────────────────────────────
    // `node_handle` befriends every `btree`, so this one can make handles
    // that hold a node, and take the node back out, as a tree does.
    template<typename T, typename Allocator>
    class btree<
        T,
        detail::btree::node_handle_testing::access_tag,
        Allocator
    > {
    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using handle_type = detail::btree::node_handle<T, Allocator>;

        using node_type = detail::btree::node<T>;

        using node_allocator_type = std::allocator_traits<
            Allocator
        >::template rebind_alloc<node_type>;

        using node_ator_traits = std::allocator_traits<node_allocator_type>;

        // ── Static Methods ──────────────────────────────────────────────────
        // Makes a node holding `T(args...)` with `alloc`, and a handle that
        // owns it.
        template<typename... Args>
        [[nodiscard]]
        static auto make(
            const Allocator& alloc,
            Args&&... args
        ) -> handle_type {
            node_allocator_type node_alloc(alloc);
            node_type* const ptr = node_ator_traits::allocate(node_alloc, 1);
            node_ator_traits::construct(
                node_alloc,
                ptr,
                std::in_place,
                std::forward<Args>(args)...
            );
            return handle_type(ptr, node_alloc);
        }

        [[nodiscard]]
        static auto get(const handle_type& handle) noexcept -> node_type* {
            return handle.ptr;
        }

        [[nodiscard]]
        static auto release(handle_type& handle) noexcept -> node_type* {
            return handle.release();
        }

        // Frees a node taken out of a handle with `release()`.
        static void free(const Allocator& alloc, node_type* const ptr) {
            node_allocator_type node_alloc(alloc);
            node_ator_traits::destroy(node_alloc, ptr);
            node_ator_traits::deallocate(node_alloc, ptr, 1);
        }
    };
} // namespace collections

namespace collections::detail::btree::node_handle_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using collections::detail::btree::node;
    using collections::detail::btree::node_handle;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // ── `struct allocation_counts` Definition ───────────────────────────
        struct allocation_counts {
            // ── Fields ──────────────────────────────────────────────────────
            int allocations = 0;

            int deallocations = 0;
        };

        // ── `struct counting_allocator` Definition ──────────────────────────
        // Counts what it allocates and frees. Two allocators are equal when
        // they share counts and an id, so tests can tell them apart.
        template<typename T, bool Propagate>
        struct counting_allocator {
            // ── Type Aliases ────────────────────────────────────────────────
            using value_type = T;

            using propagate_on_container_swap = std::bool_constant<Propagate>;

            template<typename U>
            struct rebind {
                using other = struct counting_allocator<U, Propagate>;
            };

            // ── Fields ──────────────────────────────────────────────────────
            struct allocation_counts* counts;

            int id;

            // ── Constructors ────────────────────────────────────────────────
            constexpr counting_allocator(
                struct allocation_counts* const counts,
                const int id
            ) noexcept : counts(counts), id(id) {}

            template<typename U>
            constexpr counting_allocator(
                const struct counting_allocator<U, Propagate>& other
            ) noexcept : counts(other.counts), id(other.id) {}

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend constexpr auto operator==(
                const struct counting_allocator& lhs,
                const struct counting_allocator& rhs
            ) noexcept -> bool {
                return lhs.counts == rhs.counts && lhs.id == rhs.id;
            }

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto allocate(const std::size_t n) -> T* {
                ++this->counts->allocations;
                return std::allocator<T>().allocate(n);
            }

            void deallocate(T* const ptr, const std::size_t n) noexcept {
                ++this->counts->deallocations;
                std::allocator<T>().deallocate(ptr, n);
            }
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using propagating_allocator = struct counting_allocator<
            std::shared_ptr<int>,
            true
        >;

        using fixed_allocator = struct counting_allocator<
            std::shared_ptr<int>,
            false
        >;

        using handle_type = struct node_handle<int, std::allocator<int>>;

        using propagating_handle_type = struct node_handle<
            std::shared_ptr<int>,
            propagating_allocator
        >;

        using fixed_handle_type = struct node_handle<
            std::shared_ptr<int>,
            fixed_allocator
        >;

        template<typename Allocator>
        using access = ::collections::btree<
            typename Allocator::value_type,
            struct access_tag,
            Allocator
        >;

        using int_access = access<std::allocator<int>>;

        using propagating_access = access<propagating_allocator>;

        using fixed_access = access<fixed_allocator>;
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, value_type__is_t) {
        static_assert(std::is_same_v<handle_type::value_type, int>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, allocator_type__is_allocator) {
        static_assert(
            std::is_same_v<handle_type::allocator_type, std::allocator<int>>
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, reference__is_value_reference) {
        static_assert(std::is_same_v<handle_type::reference, int&>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, container_node_type__is_node) {
        static_assert(
            std::is_same_v<handle_type::container_node_type, struct node<int>>
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, pointer__is_node_pointer) {
        static_assert(std::is_same_v<handle_type::pointer, struct node<int>*>);

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_constructible) {
        static_assert(std::is_default_constructible_v<handle_type>);

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor__is_nothrow) {
        static_assert(std::is_nothrow_default_constructible_v<handle_type>);

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor__is_empty) {
        constexpr bool empty = [] {
            const handle_type handle;
            return handle.empty();
        }();
        static_assert(empty);

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor__is_deleted) {
        static_assert(!std::is_copy_constructible_v<handle_type>);

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__is_constructible) {
        static_assert(std::is_move_constructible_v<handle_type>);

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__is_nothrow) {
        static_assert(std::is_nothrow_move_constructible_v<handle_type>);

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__transfers_node) {
        struct allocation_counts counts;
        const propagating_allocator alloc(&counts, 1);
        propagating_handle_type src_handle = propagating_access::make(
            alloc,
            std::make_shared<int>(42)
        );
        const auto* const ptr = propagating_access::get(src_handle);

        const propagating_handle_type dst_handle = std::move(src_handle);

        EXPECT_TRUE(src_handle.empty());
        EXPECT_EQ(propagating_access::get(dst_handle), ptr);
        EXPECT_EQ(*dst_handle.value(), 42);
        EXPECT_EQ(dst_handle.get_allocator(), alloc);
        EXPECT_EQ(counts.allocations, 1);
        EXPECT_EQ(counts.deallocations, 0);
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_not_trivial) {
        static_assert(!std::is_trivially_destructible_v<handle_type>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_nothrow) {
        static_assert(std::is_nothrow_destructible_v<handle_type>);

        SUCCEED();
    }

    TEST_F(destructor_tests, destroys_node) {
        struct allocation_counts counts;
        const auto value = std::make_shared<int>(42);

        {
            const propagating_handle_type handle =
                propagating_access::make(
                    propagating_allocator(&counts, 1),
                    value
                );

            EXPECT_EQ(value.use_count(), 2);
        }

        EXPECT_EQ(value.use_count(), 1);
        EXPECT_EQ(counts.allocations, 1);
        EXPECT_EQ(counts.deallocations, 1);
    }

    TEST_F(destructor_tests, empty__does_nothing) {
        struct allocation_counts counts;

        {
            propagating_handle_type handle = propagating_access::make(
                propagating_allocator(&counts, 1)
            );
            propagating_handle_type other = std::move(handle);
            static_cast<void>(other);
        }

        EXPECT_EQ(counts.allocations, 1);
        EXPECT_EQ(counts.deallocations, 1);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment__is_deleted) {
        static_assert(!std::is_copy_assignable_v<handle_type>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment__is_assignable) {
        static_assert(std::is_move_assignable_v<handle_type>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment__is_nothrow) {
        static_assert(std::is_nothrow_move_assignable_v<handle_type>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment__transfers_node) {
        struct allocation_counts counts;
        const propagating_allocator alloc(&counts, 1);
        propagating_handle_type src_handle = propagating_access::make(
            alloc,
            std::make_shared<int>(42)
        );
        const auto* const ptr = propagating_access::get(src_handle);
        propagating_handle_type dst_handle;

        dst_handle = std::move(src_handle);

        EXPECT_TRUE(src_handle.empty());
        EXPECT_EQ(propagating_access::get(dst_handle), ptr);
        EXPECT_EQ(dst_handle.get_allocator(), alloc);
        EXPECT_EQ(counts.deallocations, 0);
    }

    TEST_F(operator_tests, move_assignment__destroys_held_node) {
        struct allocation_counts counts;
        const propagating_allocator alloc(&counts, 1);
        const auto old_value = std::make_shared<int>(1);
        propagating_handle_type src_handle = propagating_access::make(
            alloc,
            std::make_shared<int>(2)
        );
        propagating_handle_type dst_handle = propagating_access::make(
            propagating_allocator(&counts, 2),
            old_value
        );

        dst_handle = std::move(src_handle);

        EXPECT_EQ(old_value.use_count(), 1);
        EXPECT_EQ(*dst_handle.value(), 2);
        EXPECT_EQ(dst_handle.get_allocator(), alloc);
        EXPECT_EQ(counts.allocations, 2);
        EXPECT_EQ(counts.deallocations, 1);
    }

    TEST_F(operator_tests, move_assignment__self_movement) {
        struct allocation_counts counts;
        const propagating_allocator alloc(&counts, 1);
        propagating_handle_type handle = propagating_access::make(
            alloc,
            std::make_shared<int>(42)
        );
        propagating_handle_type& handle_ref = handle;

        handle = std::move(handle_ref);

        ASSERT_FALSE(handle.empty());
        EXPECT_EQ(*handle.value(), 42);
        EXPECT_EQ(handle.get_allocator(), alloc);
        EXPECT_EQ(counts.deallocations, 0);
    }

    TEST_F(operator_tests, comparison__true_cases) {
        const handle_type empty_handle;
        const handle_type other_empty_handle;
        const handle_type handle = int_access::make(
            std::allocator<int>(),
            42
        );

        EXPECT_TRUE(empty_handle == other_empty_handle);
        EXPECT_TRUE(handle == handle);
        EXPECT_FALSE(empty_handle != other_empty_handle);
    }

    TEST_F(operator_tests, comparison__false_cases) {
        const handle_type empty_handle;
        const handle_type handle = int_access::make(
            std::allocator<int>(),
            42
        );
        const handle_type other_handle = int_access::make(
            std::allocator<int>(),
            42
        );

        EXPECT_FALSE(handle == other_handle);
        EXPECT_FALSE(handle == empty_handle);
        EXPECT_FALSE(empty_handle == handle);
        EXPECT_TRUE(handle != other_handle);
    }

    TEST_F(operator_tests, dereference__returns_value) {
        const handle_type handle = int_access::make(
            std::allocator<int>(),
            42
        );

        EXPECT_EQ(*handle, 42);

        *handle = 7;

        EXPECT_EQ(handle.value(), 7);
    }

    TEST_F(operator_tests, bool_conversion__is_explicit) {
        static_assert(std::is_constructible_v<bool, handle_type>);
        static_assert(!std::is_convertible_v<handle_type, bool>);

        SUCCEED();
    }

    TEST_F(operator_tests, bool_conversion__true_case) {
        const handle_type handle = int_access::make(
            std::allocator<int>(),
            42
        );

        EXPECT_TRUE(static_cast<bool>(handle));
    }

    TEST_F(operator_tests, bool_conversion__false_case) {
        const handle_type handle;

        EXPECT_FALSE(static_cast<bool>(handle));
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, empty__true_case) {
        const handle_type handle;

        EXPECT_TRUE(handle.empty());
    }

    TEST_F(method_tests, empty__false_case) {
        const handle_type handle = int_access::make(
            std::allocator<int>(),
            42
        );

        EXPECT_FALSE(handle.empty());
    }

    TEST_F(method_tests, value__returns_value) {
        const handle_type handle = int_access::make(
            std::allocator<int>(),
            42
        );

        EXPECT_EQ(handle.value(), 42);

        handle.value() = 7;

        EXPECT_EQ(*handle, 7);
    }

    TEST_F(method_tests, get_allocator__returns_allocator) {
        struct allocation_counts counts;
        const propagating_allocator alloc(&counts, 1);
        const propagating_handle_type handle =
            propagating_access::make(alloc);

        EXPECT_EQ(handle.get_allocator(), alloc);
        EXPECT_NE(handle.get_allocator(), propagating_allocator(&counts, 2));
    }

    TEST_F(method_tests, release__gives_up_node) {
        struct allocation_counts counts;
        const propagating_allocator alloc(&counts, 1);
        propagating_handle_type handle = propagating_access::make(
            alloc,
            std::make_shared<int>(42)
        );
        auto* const expected = propagating_access::get(handle);

        auto* const ptr = propagating_access::release(handle);

        EXPECT_EQ(ptr, expected);
        EXPECT_TRUE(handle.empty());
        EXPECT_EQ(counts.deallocations, 0);

        propagating_access::free(alloc, ptr);

        EXPECT_EQ(counts.deallocations, 1);
    }

    TEST_F(method_tests, swap__is_nothrow) {
        static_assert(noexcept(std::declval<handle_type&>().swap(
            std::declval<handle_type&>()
        )));
        static_assert(noexcept(std::declval<propagating_handle_type&>().swap(
            std::declval<propagating_handle_type&>()
        )));

        SUCCEED();
    }

    TEST_F(method_tests, swap__is_not_nothrow) {
        static_assert(!noexcept(std::declval<fixed_handle_type&>().swap(
            std::declval<fixed_handle_type&>()
        )));

        SUCCEED();
    }

    TEST_F(method_tests, swap__exchanges_nodes_and_allocators) {
        struct allocation_counts counts;
        const propagating_allocator alloc_1(&counts, 1);
        const propagating_allocator alloc_2(&counts, 2);
        propagating_handle_type handle_1 = propagating_access::make(
            alloc_1,
            std::make_shared<int>(1)
        );
        propagating_handle_type handle_2 = propagating_access::make(
            alloc_2,
            std::make_shared<int>(2)
        );

        handle_1.swap(handle_2);

        EXPECT_EQ(*handle_1.value(), 2);
        EXPECT_EQ(*handle_2.value(), 1);
        EXPECT_EQ(handle_1.get_allocator(), alloc_2);
        EXPECT_EQ(handle_2.get_allocator(), alloc_1);
    }

    TEST_F(method_tests, swap__moves_fixed_allocator_into_empty_handle) {
        struct allocation_counts counts;
        const fixed_allocator alloc(&counts, 1);
        fixed_handle_type handle = fixed_access::make(
            alloc,
            std::make_shared<int>(42)
        );
        fixed_handle_type empty_handle;

        handle.swap(empty_handle);

        EXPECT_TRUE(handle.empty());
        ASSERT_FALSE(empty_handle.empty());
        EXPECT_EQ(*empty_handle.value(), 42);
        EXPECT_EQ(empty_handle.get_allocator(), alloc);
    }

    TEST_F(method_tests, swap__friend_exchanges_nodes) {
        handle_type handle_1 = int_access::make(
            std::allocator<int>(),
            1
        );
        handle_type handle_2 = int_access::make(
            std::allocator<int>(),
            2
        );

        using std::swap;
        swap(handle_1, handle_2);

        EXPECT_EQ(*handle_1, 2);
        EXPECT_EQ(*handle_2, 1);
    }
} // namespace collections::detail::btree::node_handle_testing
