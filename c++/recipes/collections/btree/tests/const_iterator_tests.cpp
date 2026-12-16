// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <array>
#include <iterator>
#include <memory>
#include <ranges>
#include <type_traits>
#include <utility>
#include <vector>

// Google Test Includes
#include <gtest/gtest.h>
#include <gmock/gmock.h>

// Local Includes
#include "collections/detail/btree/const_iterator.hpp"
#include "collections/detail/btree/iterator.hpp"

namespace collections::detail::btree::const_iterator_testing {
    // ── `struct access_tag` Definition ──────────────────────────────────────
    // Selects the `btree` specialization below, which these tests use to make
    // iterators the way a tree would.
    struct access_tag {};
} // namespace collections::detail::btree::const_iterator_testing

namespace collections {
    // ── `class btree` Specialization ────────────────────────────────────────
    // `const_iterator` and `iterator` befriend every `btree`, so this one can
    // reach their private constructors, as a tree does.
    template<typename T, typename Allocator>
    class btree<
        T,
        detail::btree::const_iterator_testing::access_tag,
        Allocator
    > {
    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using iterator_type = detail::btree::iterator<T, Allocator>;

        using const_iterator_type = detail::btree::const_iterator<
            T,
            Allocator
        >;

        // ── Static Methods ──────────────────────────────────────────────────
        [[nodiscard]]
        static constexpr auto make(
            detail::btree::node_base* const current,
            detail::btree::node_base* const* const max_node
        ) noexcept -> const_iterator_type {
            return const_iterator_type(current, max_node);
        }

        [[nodiscard]]
        static constexpr auto make_iterator(
            detail::btree::node_base* const current,
            detail::btree::node_base* const* const max_node
        ) noexcept -> iterator_type {
            return iterator_type(current, max_node);
        }
    };
} // namespace collections

namespace collections::detail::btree::const_iterator_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using collections::detail::btree::const_iterator;
    using collections::detail::btree::iterator;
    using collections::detail::btree::node;
    using collections::detail::btree::node_base;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class concept_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // ── Type Aliases ────────────────────────────────────────────────────
        using iterator_type = class const_iterator<int, std::allocator<int>>;

        using mutable_iterator_type = class iterator<int, std::allocator<int>>;

        using access = ::collections::btree<
            int,
            struct access_tag,
            std::allocator<int>
        >;

        // ── Constants ───────────────────────────────────────────────────────
        constexpr std::array in_order = {1, 2, 3, 4, 5, 6, 7};

        constexpr std::array reverse_order = {7, 6, 5, 4, 3, 2, 1};

        // ── `struct sample_tree` Definition ─────────────────────────────────
        // A complete tree of seven nodes, linked in place, holding 1 through
        // 7. Each node is named by its position in order:
        //
        //   d (4)
        //   ├── b (2)
        //   │   ├── a (1)
        //   │   └── c (3)
        //   └── f (6)
        //       ├── e (5)
        //       └── g (7)
        struct sample_tree {
            // ── Fields ──────────────────────────────────────────────────────
            struct node<int> a;

            struct node<int> b;

            struct node<int> c;

            struct node<int> d;

            struct node<int> e;

            struct node<int> f;

            struct node<int> g;

            struct node_base* max_node;

            // ── Constructors ────────────────────────────────────────────────
            sample_tree() noexcept : a(std::in_place, 1),
                                     b(std::in_place, 2),
                                     c(std::in_place, 3),
                                     d(std::in_place, 4),
                                     e(std::in_place, 5),
                                     f(std::in_place, 6),
                                     g(std::in_place, 7),
                                     max_node(&g) {
                link(this->a, &this->b, nullptr, nullptr);
                link(this->b, &this->d, &this->a, &this->c);
                link(this->c, &this->b, nullptr, nullptr);
                link(this->d, nullptr, &this->b, &this->f);
                link(this->e, &this->f, nullptr, nullptr);
                link(this->f, &this->d, &this->e, &this->g);
                link(this->g, &this->f, nullptr, nullptr);
            }

            // The nodes point at each other, so a copy would point back into
            // the original tree.
            constexpr sample_tree(const struct sample_tree&) noexcept = delete;

            constexpr sample_tree(struct sample_tree&&) noexcept = delete;

            // ── Destructor ──────────────────────────────────────────────────
            constexpr ~sample_tree() noexcept = default;

            // ── Operators ───────────────────────────────────────────────────
            constexpr auto operator=(
                const struct sample_tree&
            ) noexcept -> struct sample_tree& = delete;

            constexpr auto operator=(
                struct sample_tree&&
            ) noexcept -> struct sample_tree& = delete;

            // ── Static Methods ──────────────────────────────────────────────
            static constexpr void link(
                struct node_base& node,
                struct node_base* const parent,
                struct node_base* const left,
                struct node_base* const right
            ) noexcept {
                node.parent = parent;
                node.left = left;
                node.right = right;
            }

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto at(struct node<int>& node) noexcept -> iterator_type {
                return access::make(&node, &this->max_node);
            }

            [[nodiscard]]
            auto begin() noexcept -> iterator_type {
                return this->at(this->a);
            }

            [[nodiscard]]
            auto end() noexcept -> iterator_type {
                return access::make(nullptr, &this->max_node);
            }

            [[nodiscard]]
            auto mutable_at(
                struct node<int>& node
            ) noexcept -> mutable_iterator_type {
                return access::make_iterator(&node, &this->max_node);
            }

            [[nodiscard]]
            auto mutable_end() noexcept -> mutable_iterator_type {
                return access::make_iterator(nullptr, &this->max_node);
            }
        };
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, iterator_category__is_bidirectional) {
        static_assert(
            std::is_same_v<
                iterator_type::iterator_category,
                std::bidirectional_iterator_tag
            >
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, iterator_concept__is_bidirectional) {
        static_assert(
            std::is_same_v<
                iterator_type::iterator_concept,
                std::bidirectional_iterator_tag
            >
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, value_type__is_t) {
        static_assert(std::is_same_v<iterator_type::value_type, int>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, size_type__is_size_t) {
        static_assert(std::is_same_v<iterator_type::size_type, std::size_t>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, difference_type__is_ptrdiff_t) {
        static_assert(
            std::is_same_v<iterator_type::difference_type, std::ptrdiff_t>
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, reference__is_const_reference) {
        static_assert(std::is_same_v<iterator_type::reference, const int&>);
        static_assert(
            std::is_same_v<iterator_type::const_reference, const int&>
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, pointer__is_const_pointer) {
        static_assert(std::is_same_v<iterator_type::pointer, const int*>);
        static_assert(
            std::is_same_v<iterator_type::const_pointer, const int*>
        );

        SUCCEED();
    }

    // ── Concept Tests ───────────────────────────────────────────────────────
    TEST_F(concept_tests, is_bidirectional_iterator) {
        static_assert(std::bidirectional_iterator<iterator_type>);

        SUCCEED();
    }

    TEST_F(concept_tests, is_not_random_access_iterator) {
        static_assert(!std::random_access_iterator<iterator_type>);

        SUCCEED();
    }

    TEST_F(concept_tests, is_sentinel_for_itself) {
        static_assert(std::sentinel_for<iterator_type, iterator_type>);

        SUCCEED();
    }

    TEST_F(concept_tests, is_not_writable) {
        static_assert(!std::indirectly_writable<iterator_type, int>);

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_constructible) {
        static_assert(std::is_default_constructible_v<iterator_type>);

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor__is_nothrow) {
        static_assert(std::is_nothrow_default_constructible_v<iterator_type>);

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor__has_no_value) {
        constexpr iterator_type it;
        static_assert(!it.has_value());

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor__compare_equal) {
        static_assert(iterator_type() == iterator_type());

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor__is_trivial) {
        static_assert(std::is_trivially_copy_constructible_v<iterator_type>);

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor__is_nothrow) {
        static_assert(std::is_nothrow_copy_constructible_v<iterator_type>);

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor__copies) {
        sample_tree tree;
        const iterator_type src_it = tree.at(tree.d);

        const iterator_type dst_it = src_it;

        EXPECT_EQ(src_it, tree.at(tree.d));
        EXPECT_EQ(dst_it, tree.at(tree.d));
    }

    TEST_F(constructor_tests, move_constructor__is_trivial) {
        static_assert(std::is_trivially_move_constructible_v<iterator_type>);

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__is_nothrow) {
        static_assert(std::is_nothrow_move_constructible_v<iterator_type>);

        SUCCEED();
    }

    TEST_F(constructor_tests, converting_constructor__is_implicit) {
        static_assert(
            std::is_convertible_v<mutable_iterator_type, iterator_type>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, converting_constructor__is_nothrow) {
        static_assert(
            std::is_nothrow_constructible_v<
                iterator_type,
                const mutable_iterator_type&
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, converting_constructor__is_one_way) {
        static_assert(
            !std::is_constructible_v<mutable_iterator_type, iterator_type>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, converting_constructor__keeps_position) {
        sample_tree tree;

        const iterator_type it = tree.mutable_at(tree.c);

        EXPECT_EQ(it, tree.at(tree.c));
        EXPECT_EQ(*it, 3);
    }

    TEST_F(constructor_tests, converting_constructor__keeps_max_node) {
        sample_tree tree;
        iterator_type it = tree.mutable_end();

        --it;

        EXPECT_EQ(it, tree.at(tree.g));
    }

    TEST_F(constructor_tests, converting_constructor__default) {
        const iterator_type it = mutable_iterator_type();

        EXPECT_EQ(it, iterator_type());
        EXPECT_FALSE(it.has_value());
    }

    TEST_F(constructor_tests, is_trivially_copyable) {
        static_assert(std::is_trivially_copyable_v<iterator_type>);

        SUCCEED();
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_trivial) {
        static_assert(std::is_trivially_destructible_v<iterator_type>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_nothrow) {
        static_assert(std::is_nothrow_destructible_v<iterator_type>);

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment__is_trivial) {
        static_assert(std::is_trivially_copy_assignable_v<iterator_type>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment__is_trivial) {
        static_assert(std::is_trivially_move_assignable_v<iterator_type>);

        SUCCEED();
    }

    TEST_F(operator_tests, comparison__true_cases) {
        sample_tree tree;

        EXPECT_TRUE(tree.begin() == tree.at(tree.a));
        EXPECT_TRUE(tree.at(tree.d) == tree.at(tree.d));
        EXPECT_TRUE(tree.end() == tree.end());
    }

    TEST_F(operator_tests, comparison__false_cases) {
        sample_tree tree;

        EXPECT_FALSE(tree.at(tree.a) == tree.at(tree.b));
        EXPECT_FALSE(tree.at(tree.g) == tree.end());
        EXPECT_TRUE(tree.at(tree.a) != tree.at(tree.b));
    }

    TEST_F(operator_tests, comparison__with_iterator) {
        sample_tree tree;

        EXPECT_TRUE(tree.at(tree.d) == tree.mutable_at(tree.d));
        EXPECT_TRUE(tree.mutable_at(tree.d) == tree.at(tree.d));
        EXPECT_TRUE(tree.end() == tree.mutable_end());
        EXPECT_FALSE(tree.at(tree.d) == tree.mutable_at(tree.e));
        EXPECT_TRUE(tree.mutable_at(tree.e) != tree.at(tree.d));
    }

    TEST_F(operator_tests, dereference__returns_value) {
        sample_tree tree;

        EXPECT_EQ(*tree.at(tree.a), 1);
        EXPECT_EQ(*tree.at(tree.d), 4);
        EXPECT_EQ(&*tree.at(tree.g), &tree.g.value);
    }

    TEST_F(operator_tests, dereference__is_const) {
        static_assert(
            std::is_same_v<
                decltype(*std::declval<iterator_type&>()),
                const int&
            >
        );

        SUCCEED();
    }

    TEST_F(operator_tests, arrow__returns_address) {
        sample_tree tree;

        EXPECT_EQ(tree.at(tree.e).operator->(), &tree.e.value);
    }

    TEST_F(operator_tests, pre_increment__walks_in_order) {
        sample_tree tree;
        std::vector<int> values;

        for (iterator_type it = tree.begin(); it != tree.end(); ++it) {
            values.push_back(*it);
        }

        EXPECT_THAT(values, ::testing::ElementsAreArray(in_order));
    }

    TEST_F(operator_tests, pre_increment__returns_self) {
        sample_tree tree;
        iterator_type it = tree.begin();

        EXPECT_EQ(&++it, &it);
    }

    TEST_F(operator_tests, pre_increment__largest_yields_end) {
        sample_tree tree;
        iterator_type it = tree.at(tree.g);

        ++it;

        EXPECT_EQ(it, tree.end());
    }

    TEST_F(operator_tests, post_increment__returns_previous) {
        sample_tree tree;
        iterator_type it = tree.at(tree.c);

        const iterator_type previous = it++;

        EXPECT_EQ(previous, tree.at(tree.c));
        EXPECT_EQ(it, tree.at(tree.d));
    }

    TEST_F(operator_tests, pre_decrement__walks_in_reverse) {
        sample_tree tree;
        std::vector<int> values;

        for (iterator_type it = tree.end(); it != tree.begin();) {
            --it;
            values.push_back(*it);
        }

        EXPECT_THAT(values, ::testing::ElementsAreArray(reverse_order));
    }

    TEST_F(operator_tests, pre_decrement__returns_self) {
        sample_tree tree;
        iterator_type it = tree.end();

        EXPECT_EQ(&--it, &it);
    }

    TEST_F(operator_tests, pre_decrement__end_yields_largest) {
        sample_tree tree;
        iterator_type it = tree.end();

        --it;

        EXPECT_EQ(it, tree.at(tree.g));
    }

    TEST_F(operator_tests, pre_decrement__end_follows_max_node) {
        sample_tree tree;
        iterator_type it = tree.end();

        // A tree can gain a new largest element after the iterator was made,
        // so the end must look it up when it is decremented.
        struct node<int> h{std::in_place, 8};
        h.parent = &tree.g;
        tree.g.right = &h;
        tree.max_node = &h;
        --it;

        EXPECT_EQ(it, tree.at(h));
        EXPECT_EQ(*it, 8);
    }

    TEST_F(operator_tests, pre_decrement__end_reads_max_node) {
        sample_tree tree;
        iterator_type it = tree.end();

        // The end steps straight to the tree's record of its largest
        // element, without walking the tree to check it.
        tree.max_node = &tree.c;
        --it;

        EXPECT_EQ(it, tree.at(tree.c));
    }

    TEST_F(operator_tests, pre_decrement__smallest_yields_end) {
        sample_tree tree;
        iterator_type it = tree.begin();

        --it;

        EXPECT_EQ(it, tree.end());
    }

    TEST_F(operator_tests, post_decrement__returns_previous) {
        sample_tree tree;
        iterator_type it = tree.at(tree.e);

        const iterator_type previous = it--;

        EXPECT_EQ(previous, tree.at(tree.e));
        EXPECT_EQ(it, tree.at(tree.d));
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, has_value__true_case) {
        sample_tree tree;

        EXPECT_TRUE(tree.begin().has_value());
        EXPECT_TRUE(tree.at(tree.g).has_value());
    }

    TEST_F(method_tests, has_value__false_case) {
        sample_tree tree;

        EXPECT_FALSE(tree.end().has_value());
        EXPECT_FALSE(iterator_type().has_value());
    }

    TEST_F(method_tests, value__returns_reference) {
        sample_tree tree;
        const auto value = tree.at(tree.f).value();

        ASSERT_TRUE(value.has_value());
        EXPECT_EQ(&value->get(), &tree.f.value);
        EXPECT_EQ(value->get(), 6);
    }

    TEST_F(method_tests, value__returns_nullopt) {
        sample_tree tree;

        EXPECT_FALSE(tree.end().value().has_value());
        EXPECT_FALSE(iterator_type().value().has_value());
    }

    TEST_F(method_tests, standard_library__copies_range) {
        sample_tree tree;
        const std::vector<int> values(tree.begin(), tree.end());

        EXPECT_THAT(values, ::testing::ElementsAreArray(in_order));
    }

    TEST_F(method_tests, standard_library__reverses_range) {
        sample_tree tree;
        const auto values = std::ranges::subrange(tree.begin(), tree.end()) |
            std::views::reverse;

        EXPECT_TRUE(std::ranges::equal(values, reverse_order));
    }
} // namespace collections::detail::btree::const_iterator_testing
